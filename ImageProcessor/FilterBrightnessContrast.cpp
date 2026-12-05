/**
 * @file FilterBrightnessContrast.cpp
 */

#include "FilterBrightnessContrast.h"
#include "Exceptions.h"
#include "PixelUtils.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace ip {

namespace {
	constexpr int MIN_BRIGHTNESS = -255;
	constexpr int MAX_BRIGHTNESS = 255;
	constexpr int MIN_CONTRAST = 0;
	constexpr int MAX_CONTRAST = 500;

	/// 대비 조절의 기준점(중간 회색). 이 값은 대비를 바꿔도 그대로 유지된다.
	constexpr int CONTRAST_PIVOT = 128;

	/// 퍼센트 단위 대비를 배율로 바꾸기 위한 분모.
	constexpr int PERCENT = 100;

	/// 분자의 부호와 관계없이 반올림하는 정수 나눗셈. (분모는 양수)
	constexpr int divideRounded(int numerator, int denominator) noexcept
	{
		// 음수에 절반을 더하면 0 쪽으로 치우치므로, 부호에 따라 절반을 더하거나 뺀다.
		return (numerator >= 0)
			? (numerator + denominator / 2) / denominator
			: (numerator - denominator / 2) / denominator;
	}

} // namespace

	FilterBrightnessContrast::FilterBrightnessContrast(int brightness, int contrast)
		: m_brightness(brightness)
		, m_contrast(contrast)
		, m_lut{}
	{
		if (brightness < MIN_BRIGHTNESS || brightness > MAX_BRIGHTNESS) {
			throw FilterError("brightness: brightness must be in [-255, 255] (got " + std::to_string(brightness) + ")");
		}
		if (contrast < MIN_CONTRAST || contrast > MAX_CONTRAST) {
			throw FilterError("brightness: contrast must be in [0, 500] (got " + std::to_string(contrast) + ")");
		}

		// 입력 채널 값은 0~255 뿐이므로 256 개의 결과를 미리 계산해 둔다.
		for (int value = pixel::CHANNEL_MIN; value <= pixel::CHANNEL_MAX; ++value)
		{
			const int contrasted = divideRounded((value - CONTRAST_PIVOT) * contrast, PERCENT) + CONTRAST_PIVOT;
			m_lut[static_cast<std::size_t>(value)] = pixel::clampToByte(contrasted + brightness);
		}
	}

	void FilterBrightnessContrast::applyImplementation(ImageBuffer& inImage) const
	{
		const int height = inImage.height();
		const int rowStride = inImage.rowStride();

		for (int y = 0; y < height; ++y)
		{
			std::uint8_t* rowPtr = inImage.rowPtr(y);

			// 채널(B, G, R)을 구분하지 않고 모든 채널 값에 같은 LUT 를 적용한다. (색조 유지)
			for (int i = 0; i < rowStride; ++i)
			{
				rowPtr[i] = m_lut[rowPtr[i]];
			}
		}
	}

} // namespace ip
