#pragma once
/**
 * @file FilterBrightnessContrast.h
 * @brief 밝기와 대비를 조절하는 필터.
 *
 * 출력 = (입력 - 128) x contrast / 100 + 128 + brightness  (결과는 0~255 로 클램핑)
 * 입력 채널 값이 0~255 로 한정되므로 결과를 256 칸 LUT 로 생성 시 미리 계산해 두고, 픽셀마다 조회만 한다.
 */

#include "FilterBase.h"

#include <array>
#include <cstdint>
#include <string>

namespace ip {

	class FilterBrightnessContrast final : public FilterBase
	{
	public:
		/// 기본 밝기. 모든 채널 값에 더해지는 양이다. (0 = 변화 없음)
		static constexpr int DEFAULT_BRIGHTNESS = 0;

		/// 기본 대비(퍼센트). 중간 회색(128)과의 차이를 이 비율로 늘리거나 줄인다. (100 = 변화 없음)
		static constexpr int DEFAULT_CONTRAST = 100;

		/**
		 * @param brightness 밝기 (-255~255).
		 * @param contrast   대비 퍼센트 (0~500).
		 * @throws FilterError 파라미터가 범위를 벗어난 경우.
		 */
		explicit FilterBrightnessContrast(int brightness = DEFAULT_BRIGHTNESS, int contrast = DEFAULT_CONTRAST);

		std::string name() const override {
			return "brightness:" + std::to_string(m_brightness) + ":" + std::to_string(m_contrast);
		}

	protected:
		void applyImplementation(ImageBuffer& image) const override;

	private:
		int m_brightness;
		int m_contrast;
		std::array<std::uint8_t, 256> m_lut;  // 입력 채널 값 → 출력 채널 값
	};

} // namespace ip
