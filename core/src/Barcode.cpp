/*
* Copyright 2016 Nu-book Inc.
* Copyright 2016 ZXing authors
*/
// SPDX-License-Identifier: Apache-2.0

#include "Barcode.h"

#include "BarcodeData.h"
#include "JSON.h"
#include "ZXAlgorithms.h"

#include "BitMatrix.h"

#include <cmath>
#include <list>
#include <map>
#include <numbers>
#include <utility>

#ifdef ZXING_USE_ZINT
#include <zint.h>
void zint_symbol_deleter::operator()(zint_symbol* p) const noexcept
{
	ZBarcode_Delete(p);
}
#endif

namespace ZXing {

Barcode::Barcode() : d(std::make_shared<Data>()) {}

Barcode::Barcode(Data&& data) : d(std::make_shared<Data>(std::move(data))) {}

bool Barcode::isValid() const
{
	return d && d->isValid();
}

const Error& Barcode::error() const
{
	return d->error;
}

BarcodeFormat Barcode::format() const
{
	return d->format;
}

const Position& Barcode::position() const
{
	return d->position;
}

int Barcode::rotation() const
{
	return d->rotation();
}

const std::vector<uint8_t>& Barcode::bytes() const
{
	return d->content.bytes;
}

std::vector<uint8_t> Barcode::bytesECI() const
{
	return d->content.bytesECI();
}

std::string Barcode::text(TextMode mode) const
{
	return d->content.text(mode);
}

std::string Barcode::text() const
{
	return text(d->defaultTextMode);
}

ContentType Barcode::contentType() const
{
	return d->content.type();
}

bool Barcode::hasECI() const
{
	return d->content.hasECI;
}

int Barcode::orientation() const
{
	return rotation();
}

bool Barcode::isMirrored() const
{
	return d->isMirrored;
}

bool Barcode::isInverted() const
{
	return d->isInverted;
}

std::string Barcode::symbologyIdentifier() const
{
	return d->content.symbology.toString();
}

int Barcode::sequenceSize() const
{
	return d->sai.count;
}

int Barcode::sequenceIndex() const
{
	return d->sai.index;
}

std::string Barcode::sequenceId() const
{
	return d->sai.id;
}

int Barcode::lineCount() const
{
	return d->lineCount;
}

Barcode& Barcode::setReaderOptions(const ReaderOptions& opts)
{
	if (opts.characterSet() != CharacterSet::Unknown)
		d->content.defaultCharset = opts.characterSet();
	d->defaultTextMode = opts.textMode();
	return *this;
}

ImageView Barcode::symbol() const
{
	return !d->symbol.empty() ? ImageView{d->symbol.row(0).begin(), d->symbol.width(), d->symbol.height(), ImageFormat::Lum}
							  : ImageView{};
}

#if defined(ZXING_USE_ZINT) && defined(ZXING_EXPERIMENTAL_API)
zint_symbol* Barcode::zint() const
{
	return d->zint.get();
}
#endif

std::string Barcode::extra(std::string_view key) const
{
	if (IsEqualIgnoreCase(key, "ALL")) {
		if (format() == BarcodeFormat::None)
			return {};
		auto res = StrCat(
			"{", JsonProp("Text", text(TextMode::Plain)), JsonProp("HRI", text(TextMode::HRI)),
			JsonProp("TextECI", text(TextMode::ECI)), JsonProp("Bytes", text(TextMode::Hex)),
			JsonProp("Identifier", symbologyIdentifier()), JsonProp("Format", Name(format())),
			JsonProp("Symbology", Name(Symbology(format()))), JsonProp("ContentType", isValid() ? ToString(contentType()) : ""),
			JsonProp("Position", ToString(position())), JsonProp("Rotation", rotation()), JsonProp("HasECI", hasECI()),
			JsonProp("IsMirrored", isMirrored()), JsonProp("IsInverted", isInverted()), JsonProp("ReaderInit", readerInit()),
			JsonProp("IsPartOfSequence", isPartOfSequence()), JsonProp("SequenceSize", sequenceSize(), -1),
			JsonProp("SequenceIndex", sequenceIndex(), -1), JsonProp("SequenceId", sequenceId()),
			JsonProp("IsLastInSequence", isLastInSequence()), d->extra, JsonProp("Error", ToString(error())));
		res.back() = '}';
		return res;
	}

	// clang-format off
	if (IsEqualIgnoreCase(key, "TextPlain"))        return text(TextMode::Plain);
	if (IsEqualIgnoreCase(key, "TextHRI"))          return text(TextMode::HRI);
	if (IsEqualIgnoreCase(key, "TextECI"))          return text(TextMode::ECI);
	if (IsEqualIgnoreCase(key, "TextEscaped"))      return text(TextMode::Escaped);
	if (IsEqualIgnoreCase(key, "TextHex"))          return text(TextMode::Hex);
	if (IsEqualIgnoreCase(key, "Format"))           return ToString(format());
	if (IsEqualIgnoreCase(key, "ContentType"))      return ToString(contentType());
	if (IsEqualIgnoreCase(key, "Position"))         return ToString(position());
	if (IsEqualIgnoreCase(key, "Rotation"))         return std::to_string(rotation());
	if (IsEqualIgnoreCase(key, "HasECI"))           return hasECI() ? "true" : "false";
	if (IsEqualIgnoreCase(key, "Identifier"))       return symbologyIdentifier();
	if (IsEqualIgnoreCase(key, "IsMirrored"))       return isMirrored() ? "true" : "false";
	if (IsEqualIgnoreCase(key, "IsInverted"))       return isInverted() ? "true" : "false";
	if (IsEqualIgnoreCase(key, "IsPartOfSequence")) return isPartOfSequence() ? "true" : "false";
	if (IsEqualIgnoreCase(key, "IsLastInSequence")) return isLastInSequence() ? "true" : "false";
	if (IsEqualIgnoreCase(key, "SequenceId"))       return sequenceId();
	if (IsEqualIgnoreCase(key, "SequenceIndex"))    return std::to_string(sequenceIndex());
	if (IsEqualIgnoreCase(key, "SequenceSize"))     return std::to_string(sequenceSize());
	// clang-format on

	return d->extra.empty() ? ""
		   : key.empty()    ? StrCat("{", std::string_view(d->extra).substr(0, d->extra.size() - 1), "}") // remove trailing ','
							: JsonGet<std::string>(d->extra, key).value_or(""); // make sure JsonUnescape() is called
}

bool Barcode::operator==(const Barcode& o) const
{
	return *d == *o.d;
}

bool BarcodeData::differsInAddOn(const BarcodeData& o) const
{
	auto withoutAddOn = [](const BarcodeData& r) { return r.content.bytes.asView(0, r.format == BarcodeFormat::EAN8 ? 8 : 13); };
	if (!(format & BarcodeFormat::EANUPC) || format != o.format || rotation() != o.rotation() || content.bytes == o.content.bytes
		|| !std::ranges::equal(withoutAddOn(*this), withoutAddOn(o)))
		return false;

	// Both start with the same bar. If they were read on different lines, the gap in between is up to 7% of the length in known
	// cases, while the digits below a symbol take up 10%.
	auto gap = std::min(maxAbsComponent(position.bottomLeft() - o.position.topLeft()),
						maxAbsComponent(position.topLeft() - o.position.bottomLeft()));
	auto length = std::min(maxAbsComponent(position.topRight() - position.topLeft()),
						   maxAbsComponent(o.position.topRight() - o.position.topLeft()));

	return HaveIntersectingBoundingBoxes(position, o.position) || gap < length / 8;
}

bool BarcodeData::operator==(const BarcodeData& o) const
{
	if (format != o.format)
		return false;

	// handle MatrixCodes first
	if (!(format & BarcodeFormat::AllLinear)) {
		if (error != o.error || (isValid() && content.bytes != o.content.bytes))
			return false;

		// At this point both are valid with the same content or both are in error.
		// Treat them as equal if their positions are about the same (center of one is inside the other).
		return IsInside(Center(o.position), position);
	}

	if (content.bytes != o.content.bytes || error != o.error || rotation() != o.rotation())
		return false;

	if (lineCount > 1 && o.lineCount > 1)
		return HaveIntersectingBoundingBoxes(o.position, position);

	// Created linear barcodes have no line count. If only one is created they are not equal. TODO: debatable.
	if (lineCount == 0 || o.lineCount == 0)
		return lineCount == 0 && o.lineCount == 0;

	// the following code is only meant for this or other lineCount == 1
	assert(lineCount == 1 || o.lineCount == 1);

	// sl == single line, ml = multi line
	const auto& sl = lineCount == 1 ? *this : o;
	const auto& ml = lineCount == 1 ? o : *this;

	// If one line is less than half the length of the other away from the
	// latter, we consider it to belong to the same symbol.
	// Additionally, both need to have roughly the same length (see #367).
	auto dTop = maxAbsComponent(ml.position.topLeft() - sl.position.topLeft());
	auto dBot = maxAbsComponent(ml.position.bottomLeft() - sl.position.topLeft());
	auto slLength = maxAbsComponent(sl.position.topLeft() - sl.position.bottomRight());
	bool isHorizontal = sl.position.topLeft().y == sl.position.bottomRight().y;
	// Measure the multi line length in the same direction as the single line one (not diagonally)
	// to make sure overly tall symbols don't get segmented (see #769).
	auto mlLength = isHorizontal ? std::abs(ml.position.topLeft().x - ml.position.bottomRight().x)
								 : std::abs(ml.position.topLeft().y - ml.position.bottomRight().y);

	return std::min(dTop, dBot) < slLength / 2 && std::abs(slLength - mlLength) < slLength / 5;
}

bool BarcodeData::isContradictedBy(const BarcodeData& o, bool sameLayer) const
{
	if (!(format & BarcodeFormat::AllLinear) || !o.isValid() || Symbology(format) != Symbology(o.format) || lineCount > o.lineCount
		|| content.bytes == o.content.bytes)
		return false;

	auto dir = normalized(o.position.topRight() - o.position.topLeft());
	if (std::abs(dot(dir, normalized(position.topRight() - position.topLeft()))) < 0.98) // cos(11°), tolerates slight skew
		return false;

	auto extent = [](const Position& q, PointF d) {
		return std::minmax({dot(PointF(q[0]), d), dot(PointF(q[1]), d), dot(PointF(q[2]), d), dot(PointF(q[3]), d)});
	};
	PointF normal(-dir.y, dir.x);
	auto [minAlong, maxAlong] = extent(position, dir);
	auto [minAlongO, maxAlongO] = extent(o.position, dir);
	auto [minAcross, maxAcross] = extent(position, normal);
	auto [minAcrossO, maxAcrossO] = extent(o.position, normal);

	auto length = std::min(maxAlong - minAlong, maxAlongO - minAlongO);
	auto overlapAlong = std::min(maxAlong, maxAlongO) - std::max(minAlong, minAlongO);
	auto gapAcross = std::max(minAcross, minAcrossO) - std::min(maxAcross, maxAcrossO);
	// Known misreads are slivers of about 3% and 5% of the correct symbol's thickness, so 25% leaves ample margin.
	bool isSliver = maxAcross - minAcross < 0.25 * (maxAcrossO - minAcrossO);

	// printf("sameLayer: %d, format: %s / %s, lines: %d / %d, isSliver: %d, overlap: %f, gap: %f, length: %f\n",
	// 	sameLayer, ToString(format).c_str(), ToString(o.format).c_str(), lineCount, o.lineCount, isSliver, overlapAlong, gapAcross, length);

	// 80%: readings of one symbol span nearly the same range (about 99% in known cases), neighbors side by side don't.
	// 15%: known misreads are up to 9.3% of the length away. 7%: stricter guess for non-slivers, not backed by a sample.
	return (isSliver || !sameLayer) && overlapAlong > 0.8 * length && gapAcross < (isSliver ? 0.15 : 0.07) * length;
}

Barcode MergeStructuredAppendSequence(const Barcodes& barcodes)
{
	if (barcodes.empty())
		return {};

	std::list<Barcode> allBarcodes(barcodes.begin(), barcodes.end());
	allBarcodes.sort([](const Barcode& r1, const Barcode& r2) { return r1.sequenceIndex() < r2.sequenceIndex(); });

	const BarcodeData* bd = allBarcodes.front().d.get();
	Barcode res(BarcodeData{.format = bd->format, .sai = bd->sai});
	res.d->sai.index = -1; // mark as merged sequence
	res.d->content.symbology = bd->content.symbology;
	for (const auto& barcode : allBarcodes)
		res.d->content.append(barcode.d->content);

	if (allBarcodes.back().sequenceSize() != Size(allBarcodes))
		res.d->error = FormatError("Incomplete sequence during structured append sequence merging");
	else if (!std::all_of(allBarcodes.begin(), allBarcodes.end(),
						  [&](Barcode& it) { return it.format() == allBarcodes.front().format(); }))
		res.d->error = FormatError("Format not matching during structured append sequence merging");
	else if (!std::all_of(allBarcodes.begin(), allBarcodes.end(),
						  [&](Barcode& it) { return it.sequenceId() == allBarcodes.front().sequenceId(); }))
		res.d->error = FormatError("SequenceIDs not matching during structured append sequence merging");

	return res;
}

Barcodes MergeStructuredAppendSequences(const Barcodes& barcodes)
{
	std::map<std::string, Barcodes> sas;
	for (auto& barcode : barcodes) {
		if (barcode.isPartOfSequence())
			sas[StrCat(EnumName(barcode.format()), barcode.sequenceId())].push_back(barcode);
	}

	Barcodes res;
	for (auto& [id, seq] : sas) {
		auto barcode = MergeStructuredAppendSequence(seq);
		if (barcode.isValid())
			res.push_back(std::move(barcode));
	}

	return res;
}

} // namespace ZXing
