#pragma once

/**
 * @file FilterConvolution.h
 * @brief 박스 커널 기반 컨볼루션 필터 (블러 / 샤프닝).
 *
 * 블러: 분리형 이동 합(separable running sum)으로 k×k 박스 평균을 구한다.
 *       가로 패스 → 세로 패스로 나누고, 각 패스는 창을 밀며 들어온 값은 더하고 빠진 값은 뺀다.
 *       픽셀당 연산량이 커널 크기와 무관하다.
 * 샤프닝: 언샤프 마스크. 출력 = 원본 + amount% × (원본 - 박스블러)
 *       블러를 반올림하지 않고 박스 합으로 바로 계산하므로,
 *       3x3, amount 900% 는 고전적인 [-1 -1 -1 / -1 9 -1 / -1 -1 -1] 커널과 결과가 정확히 같다. (가장자리 제외)
 *       블러와 같은 이동 합 경로를 쓰므로 커널 크기와 무관하게 빠르고, 원본 복사도 하지 않는다.
 */

#include "FilterBase.h"

#include <cstdint>
#include <string>

namespace ip {

	class FilterConvolution final : public FilterBase
	{
	public:
		enum class Mode { Blur, Sharpen };

		static constexpr int DEFAULT_KERNEL_SIZE = 3;
		static constexpr int DEFAULT_SHARPEN_AMOUNT = 100;	// 퍼센트 (100 = 1.0배)

		/**
		 * @param mode       Blur 또는 Sharpen.
		 * @param kernelSize 박스 커널 크기 (홀수, 블러 >= 1, 샤프닝 >= 3).
		 * @param amount     샤프닝 강도 퍼센트 (0~1000). 블러에서는 무시된다.
		 * @throws FilterError 인자가 범위를 벗어난 경우.
		 */
		explicit FilterConvolution(Mode mode = Mode::Blur,
			int kernelSize = DEFAULT_KERNEL_SIZE,
			int amount = DEFAULT_SHARPEN_AMOUNT);

		std::string name() const override;

	protected:
		void applyImplementation(ImageBuffer& image) const override;

	private:
		Mode m_mode;
		int m_kernelSize;
		int m_amount;
	};

} // namespace ip
