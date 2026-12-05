#pragma once

/**
 * @file FilterGrayscale.h
 * @brief 컬러 이미지를 그레이스케일로 변환하는 필터.
 *
 * ITU-R BT.601 휘도 공식을 사용한다.
 *   Y = 0.299 * R + 0.587 * G + 0.114 * B
 */

#include "FilterBase.h"

namespace ip
{
	class FilterGrayscale final : public FilterBase {
	public:
		std::string name() const override { return "grayscale"; }


	protected:
		void applyImplementation(ImageBuffer& image) const override;
	};
}


