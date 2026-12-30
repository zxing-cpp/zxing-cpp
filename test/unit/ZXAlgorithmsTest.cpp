/*
* Copyright 2022 Axel Waggershauser
*/
// SPDX-License-Identifier: Apache-2.0

#include "ZXAlgorithms.h"
#include "PerspectiveTransform.h"
#include "Quadrilateral.h"

#include "gtest/gtest.h"

using namespace ZXing;

TEST(ZXAlgorithmsTest, ToDigit)
{
	EXPECT_EQ(ToDigit(0), '0');
	EXPECT_EQ(ToDigit(9), '9');

	EXPECT_THROW(ToDigit(-1), Error);
	EXPECT_THROW(ToDigit(11), Error);
}

TEST(ZXAlgorithmsTest, ToString)
{
	EXPECT_EQ(ToString(0, 1), "0");
	EXPECT_EQ(ToString(0, 2), "00");
	EXPECT_EQ(ToString(1, 3), "001");
	EXPECT_EQ(ToString(99, 2), "99");

	EXPECT_THROW(ToString(-1, 2), Error);
	EXPECT_THROW(ToString(111, 2), Error);
}

TEST(ZXAlgorithmsTest, PerspectiveTransformRow)
{
	PerspectiveTransform transform(QuadrilateralF{{0.0, 0.0}, {10.0, 0.0}, {10.0, 8.0}, {0.0, 8.0}},
								  QuadrilateralF{{2.0, 1.0}, {13.0, 3.0}, {11.0, 9.0}, {1.0, 7.0}});
	PointF points[4];
	transform.transformRow(points, {0.5, 2.5});
	for (int i = 0; i < 4; ++i) {
		const PointF expected = transform(PointF(i + 0.5, 2.5));
		EXPECT_NEAR(points[i].x, expected.x, 1e-6);
		EXPECT_NEAR(points[i].y, expected.y, 1e-6);
	}
}

TEST(ZXAlgorithmsTest, QuadrilateralAspectRatio)
{
	constexpr double expected = 10.0 / 6.0;
	QuadrilateralF horizontal{{0, 0}, {10, 0}, {10, 6}, {0, 6}};
	QuadrilateralF vertical{{0, 0}, {6, 0}, {6, 10}, {0, 10}};
	QuadrilateralF rotated{{3.169873, -1.830127}, {11.830127, 3.169873}, {9.830127, 8.830127}, {1.169873, 3.830127}};

	EXPECT_NEAR(AspectRatio(horizontal), expected, 1e-6);
	EXPECT_NEAR(AspectRatio(vertical), 1 / expected, 1e-6);
	EXPECT_NEAR(AspectRatio(rotated), expected, 1e-3);
}

TEST(ZXAlgorithmsTest, UpdateMinMax)
{
	int m = 10, M = 0;
	UpdateMinMax(m, M, 5);
	EXPECT_EQ(m, 5);
	EXPECT_EQ(M, 5);

	UpdateMinMax(m, M, 2);
	EXPECT_EQ(m, 2);
	EXPECT_EQ(M, 5);

	m = M = 1;
	UpdateMinMax(m, M, 0);
	EXPECT_EQ(m, 0);
	EXPECT_EQ(M, 1);

	UpdateMinMax(m, M, 2);
	EXPECT_EQ(m, 0);
	EXPECT_EQ(M, 2);
}
