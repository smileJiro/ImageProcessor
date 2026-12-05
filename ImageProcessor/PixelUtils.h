#pragma once
/**
 * @file PixelUtils.h
 * @brief 여러 필터가 공유하는 픽셀 단위 연산.
 * 
 * 이미지 채널 값이 8비트 정수이고 결과 재현·검증이 쉬워 float 대신 고정소수점 정수 연산을 사용합니다.
 */

#include <cstdint>

namespace ip {

	namespace pixel {
		constexpr int CHANNEL_MIN = 0;
		constexpr int CHANNEL_MAX = 255;
		constexpr bool isInChannelRange(int value) noexcept {
			return value >= CHANNEL_MIN && value <= CHANNEL_MAX;
		}

		// ITU-R BT.601 luma 가중치 (0.299, 0.587, 0.114) 를 2^14 배한 고정소수점 계수. (합 = 16384)
		// 주의: 세 계수의 합은 반드시 2^LUMA_SHIFT (= 16384) 여야 한다. (흰색 255 → 255 보장)
		constexpr int LUMA_SHIFT = 14;
		constexpr int LUMA_WEIGHT_R = 4899;
		constexpr int LUMA_WEIGHT_G = 9617;
		constexpr int LUMA_WEIGHT_B = 1868;
		static_assert(LUMA_WEIGHT_R + LUMA_WEIGHT_G + LUMA_WEIGHT_B == (1 << LUMA_SHIFT),
			"Luma weights must sum to 2^LUMA_SHIFT");


		// 정수 값을 0~255 범위로 잘라 1바이트로 변환한다. 필터 결과 저장 시 반드시 거친다.
		constexpr std::uint8_t clampToByte(int value) noexcept {
			if (value < CHANNEL_MIN) {
				return 0;
			}
			if (value > CHANNEL_MAX) {
				return 255;
			}

			return static_cast<std::uint8_t>(value);
		}

		/// BGR 값으로부터 luma(0~255)를 계산한다.
		constexpr std::uint8_t computeLuma(std::uint8_t b, std::uint8_t g, std::uint8_t r) noexcept {
			const int weighted = LUMA_WEIGHT_B * b + LUMA_WEIGHT_G * g + LUMA_WEIGHT_R * r;

			// 0.5(= 2^(LUMA_SHIFT-1))를 더한 뒤 시프트하여 반올림한다.
			return static_cast<std::uint8_t>((weighted + (1 << (LUMA_SHIFT - 1))) >> LUMA_SHIFT);
		}

	} // namespace pixel
} // namespace ip