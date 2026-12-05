/**
 * @file TestPixelFilters.cpp
 * @brief 픽셀 단위 필터 테스트: PixelUtils, FilterBase, Grayscale, Threshold, BrightnessContrast.
 */

#include "TestFramework.h"
#include "TestHelpers.h"

#include "Exceptions.h"
#include "FilterBrightnessContrast.h"
#include "FilterGrayscale.h"
#include "FilterThreshold.h"
#include "PixelUtils.h"

using namespace ip;

// ── PixelUtils ─────────────────────────────────────────────

TEST(PixelUtils, ClampToByteLimitsRange)
{
	CHECK_EQ(pixel::clampToByte(-100), 0);
	CHECK_EQ(pixel::clampToByte(0), 0);
	CHECK_EQ(pixel::clampToByte(128), 128);
	CHECK_EQ(pixel::clampToByte(255), 255);
	CHECK_EQ(pixel::clampToByte(999), 255);
}

TEST(PixelUtils, LumaKeepsBlackAndWhite)
{
	CHECK_EQ(pixel::computeLuma(0, 0, 0), 0);
	CHECK_EQ(pixel::computeLuma(255, 255, 255), 255);  // 계수 합이 2^14 이므로 흰색 유지
}

TEST(PixelUtils, LumaFollowsBt601Weights)
{
	// 255 × (0.299, 0.587, 0.114) 를 반올림한 값
	CHECK_EQ(pixel::computeLuma(0, 0, 255), 76);   // R
	CHECK_EQ(pixel::computeLuma(0, 255, 0), 150);  // G
	CHECK_EQ(pixel::computeLuma(255, 0, 0), 29);   // B
}

TEST(PixelUtils, LumaOfGrayIsSameGray)
{
	for (int v = 0; v <= 255; ++v) {
		const auto g = static_cast<std::uint8_t>(v);
		CHECK_EQ(pixel::computeLuma(g, g, g), g);
	}
}

// ── FilterBase ─────────────────────────────────────────────

TEST(FilterBase, ApplyOnEmptyImageThrows)
{
	ImageBuffer empty;
	CHECK_THROWS(FilterGrayscale().apply(empty), FilterError);
	CHECK_THROWS(FilterThreshold().apply(empty), FilterError);
}

// ── Grayscale ──────────────────────────────────────────────

TEST(Grayscale, WritesLumaToAllChannels)
{
	const ImageBuffer original = test::makeRandom(17, 9, 1);
	ImageBuffer image = original;
	FilterGrayscale().apply(image);

	for (int y = 0; y < image.height(); ++y) {
		for (int x = 0; x < image.width(); ++x) {
			const auto expected = pixel::computeLuma(
				static_cast<std::uint8_t>(test::at(original, x, y, 0)),
				static_cast<std::uint8_t>(test::at(original, x, y, 1)),
				static_cast<std::uint8_t>(test::at(original, x, y, 2)));
			CHECK_EQ(test::at(image, x, y, 0), expected);
			CHECK_EQ(test::at(image, x, y, 1), expected);
			CHECK_EQ(test::at(image, x, y, 2), expected);
		}
	}
}

TEST(Grayscale, IsIdempotent)
{
	ImageBuffer once = test::makeRandom(8, 8, 2);
	FilterGrayscale().apply(once);
	ImageBuffer twice = once;
	FilterGrayscale().apply(twice);
	CHECK(test::sameImage(once, twice));
}

// ── Threshold ──────────────────────────────────────────────

TEST(Threshold, ValueEqualToThresholdBecomesBlack)
{
	ImageBuffer equal = test::makeGray(3, 3, 128);
	FilterThreshold(128).apply(equal);
	CHECK_EQ(test::at(equal, 1, 1), 0);  // luma > threshold 일 때만 흰색

	ImageBuffer above = test::makeGray(3, 3, 129);
	FilterThreshold(128).apply(above);
	CHECK_EQ(test::at(above, 1, 1), 255);
}

TEST(Threshold, OutputIsBinary)
{
	ImageBuffer image = test::makeRandom(20, 10, 3);
	FilterThreshold(100).apply(image);
	CHECK(test::isBinaryGray(image));
}

TEST(Threshold, ExtremeThresholds)
{
	ImageBuffer black = test::makeGray(2, 2, 0);
	FilterThreshold(0).apply(black);
	CHECK_EQ(test::at(black, 0, 0), 0);

	ImageBuffer white = test::makeGray(2, 2, 255);
	FilterThreshold(255).apply(white);
	CHECK_EQ(test::at(white, 0, 0), 0);  // 255 > 255 는 거짓
}

TEST(Threshold, RejectsOutOfRangeValue)
{
	CHECK_THROWS(FilterThreshold(-1), FilterError);
	CHECK_THROWS(FilterThreshold(256), FilterError);
	CHECK_NO_THROW(FilterThreshold(0));
	CHECK_NO_THROW(FilterThreshold(255));
}

TEST(Threshold, NameIncludesValue)
{
	CHECK_EQ(FilterThreshold(128).name(), std::string("threshold:128"));
	CHECK_EQ(FilterThreshold().name(), std::string("threshold:90"));
}

// ── BrightnessContrast ─────────────────────────────────────

TEST(BrightnessContrast, DefaultIsIdentity)
{
	const ImageBuffer original = test::makeRandom(16, 16, 4);
	ImageBuffer image = original;
	FilterBrightnessContrast().apply(image);
	CHECK(test::sameImage(image, original));
}

TEST(BrightnessContrast, BrightnessAddsAndClamps)
{
	ImageBuffer image = test::makeSolid(1, 1, 10, 220, 128);
	FilterBrightnessContrast(50, 100).apply(image);
	CHECK_EQ(test::at(image, 0, 0, 0), 60);
	CHECK_EQ(test::at(image, 0, 0, 1), 255);  // 270 → 255
	CHECK_EQ(test::at(image, 0, 0, 2), 178);

	ImageBuffer dark = test::makeGray(1, 1, 30);
	FilterBrightnessContrast(-50, 100).apply(dark);
	CHECK_EQ(test::at(dark, 0, 0), 0);  // -20 → 0
}

TEST(BrightnessContrast, ContrastScalesAroundPivot128)
{
	ImageBuffer zero = test::makeSolid(1, 1, 0, 100, 255);
	FilterBrightnessContrast(0, 0).apply(zero);
	CHECK_EQ(test::at(zero, 0, 0, 0), 128);
	CHECK_EQ(test::at(zero, 0, 0, 1), 128);
	CHECK_EQ(test::at(zero, 0, 0, 2), 128);

	ImageBuffer doubled = test::makeSolid(1, 1, 128, 100, 200);
	FilterBrightnessContrast(0, 200).apply(doubled);
	CHECK_EQ(test::at(doubled, 0, 0, 0), 128);  // 기준점은 그대로
	CHECK_EQ(test::at(doubled, 0, 0, 1), 72);   // (100-128)×2+128
	CHECK_EQ(test::at(doubled, 0, 0, 2), 255);  // (200-128)×2+128 = 272 → 255
}

TEST(BrightnessContrast, RejectsOutOfRangeParameters)
{
	CHECK_THROWS(FilterBrightnessContrast(-256, 100), FilterError);
	CHECK_THROWS(FilterBrightnessContrast(256, 100), FilterError);
	CHECK_THROWS(FilterBrightnessContrast(0, -1), FilterError);
	CHECK_THROWS(FilterBrightnessContrast(0, 501), FilterError);
	CHECK_NO_THROW(FilterBrightnessContrast(-255, 0));
	CHECK_NO_THROW(FilterBrightnessContrast(255, 500));
}
