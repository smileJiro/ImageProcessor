#pragma once
/**
 * @file FilterFactory.h
 * @brief 필터 명세 문자열로부터 필터 객체를 생성한다.
 *
 * 명세 형식: "<이름>" 또는 "<이름>:<파라미터>:<파라미터>..."
 *   grayscale
 *   threshold[:임계값]
 *   adaptive[:창크기[:오프셋]]
 *   brightness[:밝기[:대비%]]
 *
 * 새 필터는 FilterFactory.cpp에 파라미터를 해석하는 생성 함수를 작성하고, registry()에 CLI 이름과 생성 함수를 등록한다.
 */

#include "FilterBase.h"

#include <memory>
#include <string>

namespace ip {

	class FilterFactory
	{
	public:
		FilterFactory() = delete;  // 인스턴스화 금지 (정적 메서드만 제공)

		/**
		 * @brief 명세 문자열 하나를 해석해 필터를 생성한다.
		 * @throws FilterError 빈 명세, 알 수 없는 필터, 잘못된 파라미터인 경우.
		 */
		static std::unique_ptr<FilterBase> create(const std::string& spec);
	};

} // namespace ip