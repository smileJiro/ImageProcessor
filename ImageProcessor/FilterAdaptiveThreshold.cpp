/**
 * @file FilterAdaptiveThreshold.cpp
 */

#include "FilterAdaptiveThreshold.h"
#include "Exceptions.h"
#include "PixelUtils.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ip {

namespace {

	// 이미지의 luma를 버퍼에 기록한다.
	std::vector<std::uint8_t> buildLumaBuffer(const ImageBuffer& image) {
		const int width = image.width();
		const int height = image.height();

		std::vector<std::uint8_t> lumaBuffer(static_cast<std::size_t>(width) * height);

		for (int y = 0; y < height; ++y)
		{
			const std::uint8_t* rowPtr = image.rowPtr(y);

			for (int x = 0; x < width; ++x)
			{
				const std::uint8_t* pixelPtr = rowPtr + x * ImageBuffer::CHANNELS;

				// B,G,R
				lumaBuffer[static_cast<std::size_t>(y) * width + x] = pixel::computeLuma(pixelPtr[0], pixelPtr[1], pixelPtr[2]);
			}
		}

		return lumaBuffer;
	}

	// lumaBuffer의 값을 적분영상으로 (매번 대상 픽셀의 주변 픽셀 값을 계산하는 과정을 생략하기 위함.)
	std::vector<std::int64_t> buildIntegralImage(const std::vector<std::uint8_t>& lumaBuffer, int width, int height) {

		const int stride = width + 1;
		std::vector<std::int64_t> integral(static_cast<std::size_t>(stride) * (height + 1), 0);

		for (int y = 0; y < height; ++y)
		{
			std::int64_t rowSum = 0;
			for (int x = 0; x < width; ++x) 
			{
				rowSum += lumaBuffer[static_cast<std::size_t>(y) * width + x];

				integral[static_cast<std::size_t>(y + 1) * stride + (x + 1)] = 
					integral[static_cast<std::size_t>(y) * stride + (x + 1)] + rowSum;
			}
		}

		return integral;
	}

	/// 적분 영상에서 (x0,y0) ~ (x1,y1) 사각형(양 끝 포함)의 합을 구한다.
	std::int64_t rectSum(const std::vector<std::int64_t>& integral, int width, int x0, int y0, int x1, int y1) {
		const int stride = width + 1;
		
		// RB - RT - LB + LT (RT/LB/LT 는 패딩으로 한 칸 밀려 창 바로 바깥의 누적합을 가리킨다)
		return integral[static_cast<std::size_t>(y1 + 1) * stride + (x1 + 1)]
			 - integral[static_cast<std::size_t>(y0) * stride + (x1 + 1)]
			 - integral[static_cast<std::size_t>(y1 + 1) * stride + x0]
			 + integral[static_cast<std::size_t>(y0) * stride + x0];
	}

} // namespace


	FilterAdaptiveThreshold::FilterAdaptiveThreshold(int blockSize, int offset)
		: m_blockSize(blockSize)
		, m_offset(offset)
	{
		if (blockSize < 3 || blockSize % 2 == 0) {
			throw FilterError("adaptive: block size must be an odd number >= 3 (got " + std::to_string(blockSize) + ")");
		}
		if (!pixel::isInChannelRange(offset)) {
			throw FilterError("adaptive: offset must be in [0, 255] (got " + std::to_string(offset) + ")");
		}
	}
	void FilterAdaptiveThreshold::applyImplementation(ImageBuffer& image) const
	{
		int width = image.width();
		int height = image.height();


		// 1. luma와 적분 영상을 만든다.
		const std::vector<std::uint8_t> lumaBuffer = buildLumaBuffer(image);
		const std::vector<std::int64_t> integralImage = buildIntegralImage(lumaBuffer, width, height);

		const int radius = m_blockSize / 2;
		for (int y = 0; y < height; ++y) {
			// 창을 이미지 안으로 잘라낸다. (가장자리에서는 실제 들어 있는 픽셀만 평균)
			const int y0 = std::max(0, y - radius);
			const int y1 = std::min(height - 1, y + radius);
			std::uint8_t* rowPtr = image.rowPtr(y);

			for (int x = 0; x < width; ++x) {
				const int x0 = std::max(0, x - radius);
				const int x1 = std::min(width - 1, x + radius);

				const std::int64_t windowSum = rectSum(integralImage, width, x0, y0, x1, y1);
				const std::int64_t pixelCount = static_cast<std::int64_t>(x1 - x0 + 1) * (y1 - y0 + 1);
				const int windowMean = static_cast<int>((windowSum + pixelCount / 2) / pixelCount);  // 반올림한 창의 luma 평균

				const int localThreshold = windowMean - m_offset;
				const int pixelLuma = lumaBuffer[static_cast<std::size_t>(y) * width + x];
				const std::uint8_t binary = (pixelLuma > localThreshold) ? 255 : 0;

				std::uint8_t* pixelPtr = rowPtr + x * ImageBuffer::CHANNELS;
				pixelPtr[0] = binary;
				pixelPtr[1] = binary;
				pixelPtr[2] = binary;
			}
		}
	}

}// namespace ip