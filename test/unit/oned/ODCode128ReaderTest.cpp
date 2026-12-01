/*
* Copyright 2021 gitlost
*/
// SPDX-License-Identifier: Apache-2.0

#include "oned/ODCode128Reader.h"
#include "oned/ODCode128Patterns.h"

#include "ReaderOptions.h"
#include "Barcode.h"

#include "gtest/gtest.h"

#include <initializer_list>

using namespace ZXing;
using namespace ZXing::OneD;

constexpr int A = 103, B = 104, C = 105;

// Helper to call decodePattern() from raw codeword constants.
static Barcode parse(std::initializer_list<int> codes)
{
	PatternRow row;
	row.push_back(0); // Leading quiet zone
	for (int code : codes)
		for (auto width : Code128::CODE_PATTERNS[code])
			row.push_back(width);
	row.insert(row.end(), { 2, 3, 3, 1, 1, 1, 2, 0 }); // Stop pattern

	std::unique_ptr<Code128Reader::DecodingState> state;
	ReaderOptions opts;
	Code128Reader reader(opts);
	PatternView next(row);
	return reader.decodePattern(0, next, state);
}

TEST(ODCode128ReaderTest, SymbologyIdentifier)
{
	{
		// Plain "2001"
		auto result = parse({ C, 20, 1, 24 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C0");
		EXPECT_EQ(result.text(), "2001");
	}

	{
		// GS1 "(20)01"
		auto result = parse({ C, 102, 20, 1, 44 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C1");
		EXPECT_EQ(result.text(TextMode::HRI), "(20)01");
	}

	{
		// AIM "A FNC1 B"
		auto result = parse({ B, 33, 102, 34, 31 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C2");
		EXPECT_EQ(result.text(), "AB");
	}

	{
		// AIM "z FNC1 B"
		auto result = parse({ B, 90, 102, 34, 88 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C2");
		EXPECT_EQ(result.text(), "zB");
	}

	{
		// AIM "99 FNC1 A"
		auto result = parse({ C, 99, 102, 101, 33, 19 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C2");
		EXPECT_EQ(result.text(), "99A");
	}

	{
		// Bad AIM Application Indicator "? FNC1 B"
		auto result = parse({ B, 31, 102, 34, 29 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C0"); // Just ignoring, not giving FormatError
		EXPECT_EQ(result.text(), "?<GS>B");
	}

	{
		// Double initial FNC1s "FNC1 FNC1" - only drop first (GS1) not both
		auto result = parse({ B, 102, 102, 102 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C1");
		EXPECT_EQ(result.text(), "<GS>");
	}

	{
		// AIM "A FNC1 FNC1" - only drop first (AIM) not both
		auto result = parse({ B, 33, 102, 102, 29 });
		EXPECT_EQ(result.symbologyIdentifier(), "]C2");
		EXPECT_EQ(result.text(), "A<GS>");
	}
}

TEST(ODCode128ReaderTest, ChecksumFunctionCodesDoNotAffectResult)
{
	// Start B, "As": the checksum is FNC2 (104 + 33 + 2 * 83 = 303 mod 103 = 97).
	auto fnc2Checksum = parse({ B, 33, 83, 97 });
	EXPECT_EQ(fnc2Checksum.symbologyIdentifier(), "]C0");
	EXPECT_FALSE(fnc2Checksum.readerInit());
	EXPECT_EQ(fnc2Checksum.text(), "As");

	// Start C, switch to B: the checksum is FNC1 (105 + 100 = 102 mod 103).
	auto fnc1Checksum = parse({ C, 100, 102 });
	EXPECT_FALSE(fnc1Checksum.isValid());

	// Start B, DEL: the checksum is FNC3 (104 + 95 = 96 mod 103).
	auto fnc3Checksum = parse({ B, 95, 96 });
	EXPECT_FALSE(fnc3Checksum.readerInit());
	EXPECT_EQ(fnc3Checksum.text(), std::string(1, '\x7f'));
}

TEST(ODCode128ReaderTest, ReaderInit)
{
	{
		// Null
		auto result = parse({ C, 92, 94 });
		EXPECT_FALSE(result.readerInit());
		EXPECT_EQ(result.text(), "92");
	}

	{
		// Set (FNC3 first)
		auto result = parse({ B, 96, 99, 92, 56 });
		EXPECT_TRUE(result.readerInit());
		EXPECT_EQ(result.text(), "92");
	}

	{
		// Set (FNC3 between "9" and "2" )
		auto result = parse({ B, 25, 96, 18, 66 });
		EXPECT_TRUE(result.readerInit());
		EXPECT_EQ(result.text(), "92");
	}
}

TEST(ODCode128ReaderTest, RejectsMissingAndEmptyPayloadSymbols)
{
	for (int start : { A, B, C })
		EXPECT_FALSE(parse({ start }).isValid());

	EXPECT_FALSE(parse({ A, 0 }).isValid());
	EXPECT_FALSE(parse({ B, 1 }).isValid());
	EXPECT_FALSE(parse({ C, 2 }).isValid());

	EXPECT_FALSE(parse({ C, 101, 0 }).isValid());
}

TEST(ODCode128ReaderTest, SingleFNC3ReaderInitialization)
{
	auto readerInitA = parse({ A, 96, 96 });
	EXPECT_TRUE(readerInitA.readerInit());
	EXPECT_TRUE(readerInitA.text().empty());

	auto readerInitB = parse({ B, 96, 97 });
	EXPECT_TRUE(readerInitB.readerInit());
	EXPECT_TRUE(readerInitB.text().empty());
}

TEST(ODCode128ReaderTest, AllNonPrintableChecksumsInAllCodeSets)
{
	for (int start : { A, B, C }) {
		for (int targetChecksum = 96; targetChecksum <= 102; ++targetChecksum) {
			const int c1 = (targetChecksum - start - 60 + 206) % 103;
			const int c2 = 30;
			auto result = parse({ start, c1, c2, targetChecksum });

			if (start == C)
				EXPECT_EQ(result.text(), ToString(c1, 2) + ToString(c2, 2));
			else
				EXPECT_EQ(result.text(), std::string({ static_cast<char>(' ' + c1), static_cast<char>(' ' + c2) }));
		}
	}
}

TEST(ODCode128ReaderTest, ShiftFollowedByLatch)
{
	EXPECT_TRUE(parse({ A, 98, 99, 12, 34, 56 }).isValid()) << "latch=C";
	EXPECT_TRUE(parse({ A, 98, 100, 65, 81 }).isValid()) << "latch=B";
	EXPECT_TRUE(parse({ A, 98, 101, 65, 83 }).isValid()) << "latch=A";

	EXPECT_TRUE(parse({ B, 98, 99, 12, 34, 57 }).isValid()) << "latch=C";
	EXPECT_TRUE(parse({ B, 98, 100, 65, 82 }).isValid()) << "latch=B";
	EXPECT_TRUE(parse({ B, 98, 101, 65, 84 }).isValid()) << "latch=A";
}

TEST(ODCode128ReaderTest, FNC4WithShiftAndCodeC)
{
	auto shiftedFNC4 = parse({ A, 98, 101, 65, 83 });
	EXPECT_TRUE(shiftedFNC4.isValid());

	auto latchedFNC4 = parse({ A, 101, 99, 12, 34, 59 });
	EXPECT_TRUE(latchedFNC4.isValid());
}

#if ZXING_ENABLE_UNICODE
TEST(ODCode128ReaderTest, ISO8859_1)
{
	{
		// "aé<U+A0>" (NBSP)
		auto result = parse({ B, 65, 100, 73, 100, 0, 61 });
		EXPECT_EQ(result.text(), "a\u00E9\u00A0");
	}
}
#endif // ZXING_ENABLE_UNICODE
