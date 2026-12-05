#pragma once
/**
 * @file FilterAdaptiveThreshold.h
 * @brief 주변 영역의 평균 밝기를 기준으로 픽셀마다 임계값을 정하는 적응형 이진화 필터.
 * 
 * 전역 Threshold로 이진화 결과 품질이 좋지 않아 해결 방법을 찾아 만들어 보았습니다.
 * 핵심 아이디어: 픽셀마다 주변 창의 평균 밝기를 기준으로 threshold를 결정한다. 
 * 
 * 각 픽셀의 luma 가 (blockSize x blockSize 창의 평균 luma - offset) 보다 크면 흰색(255), 아니면 검은색(0).
 * 조명이 고르지 않은 이미지에서도 "주변보다 확실히 어두운 영역"을 일관되게 분리한다.
 */

#include "FilterBase.h"

#include <string>

namespace ip
{
	class FilterAdaptiveThreshold :public FilterBase
	{
	public:
		// 기본 창 크기. 대상(글자)보다 충분히 크고 조명 변화보다는 작게 잡는다.
		static constexpr int DEFAULT_BLOCK_SIZE = 31;

		// 기본 오프셋. 클수록 바탕의 잔점이 줄고, 너무 크면 옅은 획이 끊긴다.
		static constexpr int DEFAULT_OFFSET = 10;
		explicit FilterAdaptiveThreshold(int blockSize = DEFAULT_BLOCK_SIZE,
										 int offset = DEFAULT_OFFSET);
		// FilterBase을(를) 통해 상속됨
		std::string name() const override {
			return "adaptive:" + std::to_string(m_blockSize) + ":" + std::to_string(m_offset);
		}

	protected:
		void applyImplementation(ImageBuffer& image) const override;

	private:
		int m_blockSize;
		int m_offset;
	};

} // namespace ip
