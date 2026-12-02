// SPDX-License-Identifier: Apache-2.0

#include "ImageView.h"

#include "gtest/gtest.h"

using namespace ZXing;

TEST(ImageViewTest, BoundsChecks)
{
	uint8_t data = 0;

	EXPECT_THROW(ImageView(&data, -1, 1, 1, ImageFormat::Lum), std::invalid_argument);
	EXPECT_THROW(ImageView(&data, 2, 2, 1, ImageFormat::Lum, 1), std::invalid_argument);
	EXPECT_THROW(ImageView(&data, 3, 1, 1, ImageFormat::RGB, 3, 2), std::invalid_argument);
	EXPECT_THROW(ImageView(&data, 1, 1, 2, ImageFormat::Lum), std::invalid_argument);

	// overflow checks
	EXPECT_THROW(ImageView(&data, 0, 32768, 32768, ImageFormat::Lum, 0, 131072), std::invalid_argument);
	EXPECT_THROW(ImageView(&data, 0, 1, 32768, ImageFormat::Lum, 131072), std::invalid_argument);

	ImageView iv;
	EXPECT_EQ(iv.data(), nullptr);
	EXPECT_EQ(iv.width(), 0);
	EXPECT_EQ(iv.height(), 0);
	EXPECT_EQ(iv.data(), iv.rotated(90).data());

	auto cropped = iv.cropped(0, 0, 1, 1);
	EXPECT_EQ(cropped.data(), nullptr);
	EXPECT_EQ(cropped.width(), 0);
	EXPECT_EQ(cropped.height(), 0);

	EXPECT_EQ(iv.subsampled(2).data(), nullptr);
}

TEST(ImageViewTest, AllocationBoundsChecks)
{
	EXPECT_THROW(Image(-1, 1), std::invalid_argument);
	EXPECT_THROW(Image(1, -1), std::invalid_argument);
	EXPECT_THROW(Image(32768, 32768, ImageFormat::RGBA), std::invalid_argument);
	EXPECT_THROW(Image(32768, 32768, ImageFormat::RGB), std::invalid_argument);
}
