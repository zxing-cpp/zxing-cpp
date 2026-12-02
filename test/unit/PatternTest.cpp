/*
* Copyright 2022 Axel Waggershauser
*/
// SPDX-License-Identifier: Apache-2.0

#include "Pattern.h"

#include "gtest/gtest.h"

using namespace ZXing;

constexpr int N = 33;

PatternRow pr;

TEST(PatternTest, AllWhite)
{
	for (int s = 1; s <= N; ++s) {
		std::vector<uint8_t> in(s, 0);
		GetPatternRow(Range{in}, pr);

		EXPECT_EQ(pr.size(), 1);
		EXPECT_EQ(pr[0], s);
	}
}

TEST(PatternTest, AllBlack)
{
	for (int s = 1; s <= N; ++s) {
		std::vector<uint8_t> in(s, 0xff);
		GetPatternRow(Range{in}, pr);

		EXPECT_EQ(pr.size(), 3);
		EXPECT_EQ(pr[0], 0);
		EXPECT_EQ(pr[1], s);
		EXPECT_EQ(pr[2], 0);
	}
}

TEST(PatternTest, SetBytes)
{
	std::vector<uint8_t> in = {0, 1, 1, 0, 0xff, 0xff, 0};
	GetPatternRow(Range{in}, pr);

	EXPECT_EQ(pr, PatternRow({1, 2, 1, 2, 1}));
}

TEST(PatternTest, BlackWhite)
{
	for (int s = 1; s <= N; ++s) {
		std::vector<uint8_t> in(N, 0);
		std::fill_n(in.data(), s, 0xff);
		GetPatternRow(Range{in}, pr);

		EXPECT_EQ(pr.size(), 3);
		EXPECT_EQ(pr[0], 0);
		EXPECT_EQ(pr[1], s);
		EXPECT_EQ(pr[2], N - s);
	}
}

TEST(PatternTest, WhiteBlack)
{
	for (int s = 0; s < N; ++s) {
		std::vector<uint8_t> in(N, 0xff);
		std::fill_n(in.data(), s, 0);
		GetPatternRow(Range{in}, pr);

		EXPECT_EQ(pr.size(), 3);
		EXPECT_EQ(pr[0], s);
		EXPECT_EQ(pr[1], N - s);
		EXPECT_EQ(pr[2], 0);
	}
}

TEST(PatternTest, MultipleTransitionsPerBlock)
{
	for (int size = 1; size <= 130; ++size) {
		for (int run = 1; run <= 17; ++run) {
			for (int first = 0; first < 2; ++first) {
				std::vector<uint8_t> in(size);
				PatternRow expected(1, 0);
				bool previous = false;
				for (int index = 0; index < size; ++index) {
					bool value = (index / run + first) % 2;
					in[index] = value ? 0xff : 0;
					if (value != previous)
						expected.push_back(0);
					++expected.back();
					previous = value;
				}
				if (previous)
					expected.push_back(0);

				GetPatternRow(Range{in}, pr);
				EXPECT_EQ(pr, expected) << "size=" << size << " run=" << run << " first=" << first;
			}
		}
	}
}
