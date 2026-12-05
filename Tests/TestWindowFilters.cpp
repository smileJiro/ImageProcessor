/**
 * @file TestWindowFilters.cpp
 * @brief 창(window) 기반 필터 테스트: AdaptiveThreshold, Convolution(블러/샤프닝).
 *
 * 최적화된 구현(적분 영상, 분리형 이동 합)을 픽셀마다 창을 다시 더하는 단순 참조 구현과 비교해
 * 가장자리 처리와 반올림까지 결과가 정확히 같은지 확인한다.
 */

#include "TestFramework.h"
#include "TestHelpers.h"

#include "Exceptions.h"
#include "FilterAdaptiveThreshold.h"
#include "FilterConvolution.h"
#include "PixelUtils.h"

#include <algorithm>
#include <cstdint>
#include <vector>

using namespace ip;

namespace {

	std::int64_t divideRounded(std::int64_t numerator, std::int64_t denominator)
	{
		return numerator >= 0 ? (numerator + denominator / 2) / denominator
			: (numerator - denominator / 2) / denominator;
	}

	/// 단순 참조 구현: 적응형 이진화. 창은 이미지 안으로 잘라 평균한다.
	ImageBuffer referenceAdaptive(const ImageBuffer& src, int blockSize, int offset)
	{
		const int w = src.width(), h = src.height(), r = blockSize / 2;
		std::vector<int> luma(static_cast<std::size_t>(w) * h);
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				luma[static_cast<std::size_t>(y) * w + x] = pixel::computeLuma(
					static_cast<std::uint8_t>(test::at(src, x, y, 0)),
					static_cast<std::uint8_t>(test::at(src, x, y, 1)),
					static_cast<std::uint8_t>(test::at(src, x, y, 2)));
			}
		}

		ImageBuffer out(w, h);
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				std::int64_t sum = 0, n = 0;
				for (int yy = std::max(0, y - r); yy <= std::min(h - 1, y + r); ++yy) {
					for (int xx = std::max(0, x - r); xx <= std::min(w - 1, x + r); ++xx) {
						sum += luma[static_cast<std::size_t>(yy) * w + xx];
						++n;
					}
				}
				const int mean = static_cast<int>((sum + n / 2) / n);
				const auto v = static_cast<std::uint8_t>(luma[static_cast<std::size_t>(y) * w + x] > mean - offset ? 255 : 0);
				test::setPixel(out, x, y, v, v, v);
			}
		}
		return out;
	}

	/// 단순 참조 구현: 박스 블러(sharpen=false) 또는 언샤프 마스크(sharpen=true).
	ImageBuffer referenceConvolution(const ImageBuffer& src, int kernel, bool sharpen, int amount)
	{
		const int w = src.width(), h = src.height(), r = kernel / 2;
		ImageBuffer out(w, h);
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				for (int c = 0; c < 3; ++c) {
					std::int64_t sum = 0, n = 0;
					for (int yy = std::max(0, y - r); yy <= std::min(h - 1, y + r); ++yy) {
						for (int xx = std::max(0, x - r); xx <= std::min(w - 1, x + r); ++xx) {
							sum += test::at(src, xx, yy, c);
							++n;
						}
					}
					const std::int64_t original = test::at(src, x, y, c);
					int value = 0;
					if (!sharpen) {
						value = static_cast<int>((sum + n / 2) / n);
					}
					else {
						const std::int64_t v = original + divideRounded((original * n - sum) * amount, 100 * n);
						value = static_cast<int>(std::clamp<std::int64_t>(v, 0, 255));
					}
					out.rowPtr(y)[x * 3 + c] = static_cast<std::uint8_t>(value);
				}
			}
		}
		return out;
	}

} // namespace

// ── AdaptiveThreshold ──────────────────────────────────────

TEST(AdaptiveThreshold, UniformImageDependsOnOffset)
{
	ImageBuffer withOffset = test::makeGray(8, 8, 100);
	FilterAdaptiveThreshold(3, 10).apply(withOffset);
	CHECK_EQ(test::at(withOffset, 4, 4), 255);  // 100 > 100 - 10

	ImageBuffer noOffset = test::makeGray(8, 8, 100);
	FilterAdaptiveThreshold(3, 0).apply(noOffset);
	CHECK_EQ(test::at(noOffset, 4, 4), 0);  // 100 > 100 는 거짓
}

TEST(AdaptiveThreshold, DarkSpotOnBrightBackground)
{
	ImageBuffer image = test::makeGray(5, 5, 200);
	test::setPixel(image, 2, 2, 0, 0, 0);
	FilterAdaptiveThreshold(3, 10).apply(image);

	CHECK_EQ(test::at(image, 2, 2), 0);    // 주변보다 확실히 어두움
	CHECK_EQ(test::at(image, 1, 1), 255);  // 창 평균 178, 기준 168 < 200
	CHECK_EQ(test::at(image, 0, 0), 255);  // 가장자리 (창이 잘림)
}

TEST(AdaptiveThreshold, MatchesReferenceImplementation)
{
	const ImageBuffer src = test::makeRandom(23, 17, 5);
	const int blockSizes[] = { 3, 5, 9, 15 };
	const int offsets[] = { 0, 10, 30 };
	for (int block : blockSizes) {
		for (int offset : offsets) {
			ImageBuffer actual = src;
			FilterAdaptiveThreshold(block, offset).apply(actual);
			CHECK(test::sameImage(actual, referenceAdaptive(src, block, offset)));
		}
	}
}

TEST(AdaptiveThreshold, BlockLargerThanImage)
{
	const ImageBuffer src = test::makeRandom(4, 3, 6);
	ImageBuffer actual = src;
	CHECK_NO_THROW(FilterAdaptiveThreshold(31, 10).apply(actual));
	CHECK(test::sameImage(actual, referenceAdaptive(src, 31, 10)));
}

TEST(AdaptiveThreshold, SinglePixelImage)
{
	ImageBuffer image = test::makeGray(1, 1, 50);
	FilterAdaptiveThreshold(3, 10).apply(image);
	CHECK_EQ(test::at(image, 0, 0), 255);  // 평균이 자기 자신 → 50 > 40
}

TEST(AdaptiveThreshold, RejectsInvalidParameters)
{
	CHECK_THROWS(FilterAdaptiveThreshold(1, 10), FilterError);   // 3 미만
	CHECK_THROWS(FilterAdaptiveThreshold(4, 10), FilterError);   // 짝수
	CHECK_THROWS(FilterAdaptiveThreshold(31, -1), FilterError);
	CHECK_THROWS(FilterAdaptiveThreshold(31, 256), FilterError);
	CHECK_NO_THROW(FilterAdaptiveThreshold(3, 0));
}

// ── Convolution: 블러 ──────────────────────────────────────

TEST(ConvolutionBlur, KernelOneIsIdentity)
{
	const ImageBuffer original = test::makeRandom(10, 7, 7);
	ImageBuffer image = original;
	FilterConvolution(FilterConvolution::Mode::Blur, 1).apply(image);
	CHECK(test::sameImage(image, original));
}

TEST(ConvolutionBlur, UniformImageUnchanged)
{
	const ImageBuffer original = test::makeSolid(9, 9, 30, 120, 240);
	ImageBuffer image = original;
	FilterConvolution(FilterConvolution::Mode::Blur, 5).apply(image);
	CHECK(test::sameImage(image, original));
}

TEST(ConvolutionBlur, EdgesAverageOnlyInsidePixels)
{
	// 1행 [0, 90, 180], 커널 3
	ImageBuffer image(3, 1);
	test::setPixel(image, 0, 0, 0, 0, 0);
	test::setPixel(image, 1, 0, 90, 90, 90);
	test::setPixel(image, 2, 0, 180, 180, 180);
	FilterConvolution(FilterConvolution::Mode::Blur, 3).apply(image);

	CHECK_EQ(test::at(image, 0, 0), 45);   // (0 + 90) / 2
	CHECK_EQ(test::at(image, 1, 0), 90);   // (0 + 90 + 180) / 3
	CHECK_EQ(test::at(image, 2, 0), 135);  // (90 + 180) / 2
}

TEST(ConvolutionBlur, MatchesReferenceImplementation)
{
	const ImageBuffer src = test::makeRandom(21, 13, 8);
	const int kernels[] = { 3, 5, 7, 15, 31 };
	for (int k : kernels) {
		ImageBuffer actual = src;
		FilterConvolution(FilterConvolution::Mode::Blur, k).apply(actual);
		CHECK(test::sameImage(actual, referenceConvolution(src, k, false, 0)));
	}
}

// ── Convolution: 샤프닝 ────────────────────────────────────

TEST(ConvolutionSharpen, ZeroAmountIsIdentity)
{
	const ImageBuffer original = test::makeRandom(10, 10, 9);
	ImageBuffer image = original;
	FilterConvolution(FilterConvolution::Mode::Sharpen, 3, 0).apply(image);
	CHECK(test::sameImage(image, original));
}

TEST(ConvolutionSharpen, UniformImageUnchanged)
{
	const ImageBuffer original = test::makeGray(7, 7, 77);
	ImageBuffer image = original;
	FilterConvolution(FilterConvolution::Mode::Sharpen, 3, 300).apply(image);
	CHECK(test::sameImage(image, original));
}

TEST(ConvolutionSharpen, Amount900EqualsClassicKernel)
{
	// 3x3, amount 900% 는 [-1 -1 -1 / -1 9 -1 / -1 -1 -1] 커널과 같다 (가장자리 제외).
	const ImageBuffer src = test::makeRandom(12, 10, 10);
	ImageBuffer image = src;
	FilterConvolution(FilterConvolution::Mode::Sharpen, 3, 900).apply(image);

	for (int y = 1; y < src.height() - 1; ++y) {
		for (int x = 1; x < src.width() - 1; ++x) {
			for (int c = 0; c < 3; ++c) {
				int neighbors = 0;
				for (int dy = -1; dy <= 1; ++dy) {
					for (int dx = -1; dx <= 1; ++dx) {
						if (dx != 0 || dy != 0) {
							neighbors += test::at(src, x + dx, y + dy, c);
						}
					}
				}
				const int classic = std::clamp(9 * test::at(src, x, y, c) - neighbors, 0, 255);
				CHECK_EQ(test::at(image, x, y, c), classic);
			}
		}
	}
}

TEST(ConvolutionSharpen, MatchesReferenceImplementation)
{
	const ImageBuffer src = test::makeRandom(19, 11, 11);
	const int kernels[] = { 3, 5, 9 };
	const int amounts[] = { 50, 100, 250, 1000 };
	for (int k : kernels) {
		for (int amount : amounts) {
			ImageBuffer actual = src;
			FilterConvolution(FilterConvolution::Mode::Sharpen, k, amount).apply(actual);
			CHECK(test::sameImage(actual, referenceConvolution(src, k, true, amount)));
		}
	}
}

// ── Convolution: 파라미터 ──────────────────────────────────

TEST(Convolution, RejectsInvalidParameters)
{
	using Mode = FilterConvolution::Mode;
	CHECK_THROWS(FilterConvolution(Mode::Blur, 0), FilterError);
	CHECK_THROWS(FilterConvolution(Mode::Blur, 2), FilterError);
	CHECK_THROWS(FilterConvolution(Mode::Sharpen, 1, 100), FilterError);  // 샤프닝은 3 이상
	CHECK_THROWS(FilterConvolution(Mode::Sharpen, 3, -1), FilterError);
	CHECK_THROWS(FilterConvolution(Mode::Sharpen, 3, 1001), FilterError);
	CHECK_NO_THROW(FilterConvolution(Mode::Blur, 1));
	CHECK_NO_THROW(FilterConvolution(Mode::Blur, 3, -1));  // 블러에서는 amount 무시
}

TEST(Convolution, NameReflectsMode)
{
	using Mode = FilterConvolution::Mode;
	CHECK_EQ(FilterConvolution(Mode::Blur, 5).name(), std::string("convolution:5"));
	CHECK_EQ(FilterConvolution(Mode::Sharpen, 5, 150).name(), std::string("sharpen:150:5"));
}
