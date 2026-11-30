// Copyright 2026 Axel Waggershauser
// SPDX-License-Identifier: Apache-2.0

#include "BarcodeData.h"
#include "ZXingCpp.h"

#include "gtest/gtest.h"

using namespace ZXing;
using namespace testing;
using enum BarcodeFormat;

TEST(WriteBarcodeTest, WriteBarcodeToImageInvert)
{
	BarcodeData data;
	data.format = QRCode;
	data.symbol = BitMatrix(3, 3);
	data.symbol.set(1, 1);
	Barcode bc(std::move(data));

	auto normal = WriteBarcodeToImage(bc, WriterOptions().scale(1).addQuietZones(true));
	auto inverted = WriteBarcodeToImage(bc, WriterOptions().scale(1).addQuietZones(true).invert(true));

	ASSERT_EQ(normal.width(), inverted.width());
	ASSERT_EQ(normal.height(), inverted.height());
	for (int y = 0; y < normal.height(); ++y)
		for (int x = 0; x < normal.width(); ++x)
			EXPECT_EQ(*normal.data(x, y) ^ *inverted.data(x, y), 0xff);
}

TEST(WriteBarcodeTest, WriteBarcodeToUtf8)
{
	auto bc = CreateBarcodeFromText("abcd", {Code128});
	auto utf8 = WriteBarcodeToUtf8(bc, WriterOptions());
	EXPECT_EQ(utf8, "          ██ █  █    █  █ ██    █  █    ██ █    █ ██  █    █  ██ ██ ███ ███ ██   ███ █ ██          \n");
	utf8 = WriteBarcodeToUtf8(bc, WriterOptions().addQuietZones(false));
	EXPECT_EQ(utf8, "██ █  █    █  █ ██    █  █    ██ █    █ ██  █    █  ██ ██ ███ ███ ██   ███ █ ██\n");

	EXPECT_EQ(WriteBarcodeToUtf8(Barcode(), WriterOptions()), "");
}
