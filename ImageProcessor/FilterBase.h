#pragma once

/**
 * @file FilterBase.h
 * @brief 모든 이미지 필터의 추상 기반 클래스.
 *
 * 새 필터는 name()과 applyImplementation()을 구현한다.
 * apply()는 빈 이미지를 검사한 뒤 파생 필터를 호출한다. 처리 결과는 전달받은 이미지에 기록된다. 
 */

#include "ImageBuffer.h"
#include <string>

namespace ip { 

	class FilterBase 
	{
	public:
		// 기반 클래스 포인터로 파생 객체 해제할 수 있도록 가상 소멸자를 둡니다.
		virtual ~FilterBase() = default;

	public:
		// 외부에서 Filter를 실행하는 단일 진입점. 공통 검증 후 applyImplementation() 을 호출한다.
		void apply(ImageBuffer& image) const;

		// 로그 및 오류 메시지용 필터 이름입니다.
		virtual std::string name() const = 0;

	protected:
		// 파생 필터가 구현하는 실제 알고리즘입니다.
		virtual void applyImplementation(ImageBuffer& image) const = 0;

	};
} // namspace ip


