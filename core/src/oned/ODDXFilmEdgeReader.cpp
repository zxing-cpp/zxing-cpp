/*
 * Copyright 2023 Antoine Mérino
 * Copyright 2023 Axel Waggershauser
 */
// SPDX-License-Identifier: Apache-2.0

#include "ODDXFilmEdgeReader.h"

#include "BarcodeData.h"
#include "ReaderOptions.h"
#include "SymbologyIdentifier.h"

#include <cmath>
#include <optional>
#include <vector>

namespace ZXing::OneD {

namespace {

// Detection is made from center outward.
// We ensure the clock track is decoded before the data track to avoid false positives.
// They are two version of a DX Edge codes : with and without frame number.
// The clock track is longer if the DX code contains the frame number (more recent version)
constexpr int CLOCK_LENGTH_FN = 31;
constexpr int CLOCK_LENGTH_NO_FN = 23;

// data track length, without the start and stop patterns
constexpr int DATA_LENGTH_FN = 23;
constexpr int DATA_LENGTH_NO_FN = 15;

constexpr auto CLOCK_PATTERN_FN =
	FixedPattern<25, CLOCK_LENGTH_FN>{5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3};
constexpr auto CLOCK_PATTERN_NO_FN = FixedPattern<17, CLOCK_LENGTH_NO_FN>{5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3};
constexpr auto DATA_START_PATTERN = FixedPattern<5, 5>{1, 1, 1, 1, 1};
constexpr auto DATA_STOP_PATTERN = FixedPattern<3, 3>{1, 1, 1};

template <int N, int SUM>
bool IsPattern(PatternView& view, const FixedPattern<N, SUM>& pattern, float minQuietZone)
{
	view = view.subView(0, N);
	return view.isValid() && IsPattern(view, pattern, view.spaceInFront(), minQuietZone);
}

bool DistIsBelowThreshold(PointI a, PointI b, PointI threshold)
{
	return std::abs(a.x - b.x) <= threshold.x && std::abs(a.y - b.y) <= threshold.y;
}

// DX Film Edge clock track found on 35mm films.
struct Clock
{
	bool inverted = false; // To detect barcodes on inverted negatives, i.e. positives
	bool hasFrameNr = false; // Clock track (thus data track) with frame number (longer version)
	int rowNumber = 0;
	int xStart = 0; // Beginning of the clock track on the X-axis, in pixels
	int xStop = 0; // End of the clock track on the X-axis, in pixels

	int dataLength() const { return hasFrameNr ? DATA_LENGTH_FN : DATA_LENGTH_NO_FN; }

	float moduleSize() const { return float(xStop + 1 - xStart) / (hasFrameNr ? CLOCK_LENGTH_FN : CLOCK_LENGTH_NO_FN); }

	bool isCloseTo(PointI p, int x) const { return DistIsBelowThreshold(p, {x, rowNumber}, PointI(moduleSize() * PointF{0.5, 4})); }

	bool isCloseToStart(int x, int y) const { return isCloseTo({x, y}, xStart); }
	bool isCloseToStop(int x, int y) const { return isCloseTo({x, y}, xStop); }
};

struct DXFEState : public RowReader::DecodingState
{
	int centerRow = 0;
	std::vector<Clock> clocks;

	// see if we a clock that starts near {x, y}
	Clock* findClock(int x, int y, bool inverted)
	{
		auto i = FindIf(clocks, [start = PointI{x, y}, inverted](auto& v) {
			return v.inverted == inverted && v.rowNumber != start.y && v.isCloseToStart(start.x, start.y);
		});
		return i != clocks.end() ? &(*i) : nullptr;
	}

	// add/update clock
	void addClock(const Clock& clock)
	{
		if (Clock* i = findClock(clock.xStart, clock.rowNumber, clock.inverted))
			*i = clock;
		else
			clocks.push_back(clock);
	}
};

std::optional<Clock> CheckForClock(int rowNumber, PatternView& view)
{
	Clock clock;

	if (IsPattern(view, CLOCK_PATTERN_FN, 0.5)) // On FN versions, the decimal number can be really close to the clock
		clock.hasFrameNr = true;
	else if (IsPattern(view, CLOCK_PATTERN_NO_FN, 2.0))
		clock.hasFrameNr = false;
	else
		return {};

	clock.rowNumber = rowNumber;
	clock.xStart = view.pixelsInFront();
	clock.xStop = view.pixelsTillEnd();

	return clock;
}

} // namespace

BarcodeData DXFilmEdgeReader::decodePattern(int rowNumber, PatternView& next, std::unique_ptr<DecodingState>& state) const
{
	if (!state) {
		state = std::make_unique<DXFEState>();
		static_cast<DXFEState*>(state.get())->centerRow = rowNumber;
	}

	auto dxState = static_cast<DXFEState*>(state.get());

	// Only consider rows below the center row of the image
	if (!_opts.tryRotate() && rowNumber < dxState->centerRow - 1)
		return {};

	// Look for a pattern that is part of both the clock as well as the data track:
	// white/black/white/black, omitting the candidate's first black run.
	constexpr auto Is4x1 = [](const PatternView& view, int spaceInPixel) {
#if 0
		// Find min/max of 4 consecutive bars/spaces and make sure they are close together.
		auto a = view[1], b = view[2], c = view[3], d = view[4];
		auto m = std::min(std::min(a, b), std::min(c, d));
		auto M = std::max(std::max(a, b), std::max(c, d));
		return M <= m * 4 / 3 + 1 && spaceInPixel > m / 2;
#else
		// perform a very rough check to see if the 4 bars/spaces are close together
		auto a = view[1], b = view[2], c = view[3], d = view[4];
		auto diff = std::abs(a - b) + std::abs(a - c) + std::abs(a - d);
		return diff < a && spaceInPixel > a / 2;
#endif
	};

	// 12 is the minimum size of the data track (at least one product class bit + one parity bit)
	next = FindLeftGuard<4>(next, 10, Is4x1);
	if (!next.isValid())
		return {};

	// Inverted data with a five-module quiet zone can also match a normal clock.
	auto data = next;
	if (auto result = decodeData(rowNumber, data, *dxState); result.isValid()) {
		next = data;
		return result;
	}

	// Check if the 4x1 pattern is part of a clock track.
	for (bool inverted : {false, true}) {
		if (inverted && (!_opts.tryInvert() || next.index() == 0))
			break;
		// On an inverted clock, the search lands on the first black one-module run.
		// Move back one run to include the five-module white start.
		auto candidate = next.subView(inverted ? -1 : 0);
		if (auto clock = CheckForClock(rowNumber, candidate)) {
			clock->inverted = inverted;
			dxState->addClock(*clock);
			next = candidate;
			next.skipSymbol();
			return {};
		}
	}

	return {};
}

BarcodeData DXFilmEdgeReader::decodeData(int rowNumber, PatternView& next, DecodingState& state) const
{
	auto dxState = static_cast<DXFEState*>(&state);
	if (dxState->clocks.empty())
		return {};

	constexpr float minDataQuietZone = 0.5;
	Clock* clock = nullptr;
	for (bool inverted : {false, true}) {
		if (inverted && !_opts.tryInvert())
			break;
		auto candidate = next.subView(inverted ? 1 : 0);
		clock = dxState->findClock(candidate.pixelsInFront(), rowNumber, inverted);
		if (clock && IsPattern(candidate, DATA_START_PATTERN, minDataQuietZone)) {
			next = candidate;
			break;
		}
		clock = nullptr;
	}
	if (!clock)
		return {};

	auto xStart = next.pixelsInFront();

	// Make sure the start pattern has the proper size (approx. 5 modules)
	if (std::fabs(next.sum() / clock->moduleSize() - 5) > 1.0 )
		return {};

	// Skip the data start pattern (black, white, black, white, black)
	// The first signal bar is always white: this is the
	// separation between the start pattern and the product number
	next.skipSymbol();

	// Read the data bits
	BitArray dataBits;
	while (next.isValid(1) && dataBits.size() < clock->dataLength()) {

		// Max no. of modules is 20 spaces (with "96-0/0")
		if (int modules = std::lround(next[0] / clock->moduleSize()); modules >= 1 && modules <= 20)
			// even index means we are at a bar, otherwise at a space
			dataBits.appendBits((next.index() % 2 == 0) != clock->inverted ? 0xFFFFFFFF : 0x0, modules);
		else
			return {};

		next.shift(1);
	}

	// Check the data track length and make sure we are back on a bar
	if (dataBits.size() != clock->dataLength() || next.index() % 2 != clock->inverted)
		return {};

	next = next.subView(0, DATA_STOP_PATTERN.size());

	// Check there is the Stop pattern at the end of the data track
	// On an inverted image, the stop pattern ends in white,
	// so we ensure there is a (black) space after the stop pattern to avoid out-of-bounds reads
	if (!next.isValid(next.size() + 1) || !IsRightGuard(next, DATA_STOP_PATTERN, minDataQuietZone))
		return {};

	// The following bits are always white (=false), they are separators.
	if (dataBits.get(0) || dataBits.get(8) || (clock->hasFrameNr ? (dataBits.get(20) || dataBits.get(22)) : dataBits.get(14)))
		return {};

	// Check the parity bit
	auto signalSum = Reduce(dataBits.begin(), dataBits.end() - 2, 0);
	auto parityBit = *(dataBits.end() - 2);
	if (signalSum % 2 != (int)parityBit)
		return {};

	// Compute the DX 1 number (product number)
	auto productNumber = ToInt(dataBits, 1, 7);
	if (!productNumber)
		return {};

	// Compute the DX 2 number (generation number)
	auto generationNumber = ToInt(dataBits, 9, 4);

	// Generate the textual representation.
	// Eg: 115-10/11A means: DX1 = 115, DX2 = 10, Frame number = 11A
	std::string txt;
	txt.reserve(10);
	txt = std::to_string(productNumber) + "-" + std::to_string(generationNumber);
	if (clock->hasFrameNr) {
		auto frameNr = ToInt(dataBits, 13, 6);
		txt += "/" + std::to_string(frameNr);
		if (dataBits.get(19))
			txt += "A";
	}

	auto xStop = next.pixelsTillEnd();

	// The found data track must end near the clock track
	if (!clock->isCloseToStop(xStop, rowNumber))
		return {};

	// Update the clock coordinates with the latest corresponding data track
	// This may improve signal detection for next row iterations
	clock->xStart = xStart;
	clock->xStop = xStop;

	// ISO/IEC 15424:2008(E) specifies 'X' as 'other barcode' that can be used by the decoder manufacturer as he sees fit.
	SymbologyIdentifier si {'X', 'F'};

	auto result = LinearBarcode(BarcodeFormat::DXFilmEdge, txt, rowNumber, xStart, xStop, si);
	result.isInverted = clock->inverted;
	return result;
}

} // namespace ZXing::OneD
