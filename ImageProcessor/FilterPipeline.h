#pragma once
/**
 * @file FilterPipeline.h
 * @brief 추가된 필터들을 순서대로 이미지에 적용하는 파이프라인.
 *
 * 파이프라인은 FilterBase 만 알며, 명세 해석(CommandLineParser)과 필터 생성(FilterFactory)은 외부에서 담당한다.
 *
 * 필터를 생성자에서 한 번에 받지 않고 addFilter() 로 하나씩 추가하는 구조로 둔 것은,
 * 추후 GUI 툴로 확장할 때 단계의 추가·삭제·순서 변경 같은 편집 기능을 같은 객체에 이어서 붙일 수 있도록 하기 위함이다.
 * 현재 CLI 에서는 명령어로 구성한 뒤 실행만 하므로 추가 기능만 제공한다.
 */

#include "FilterBase.h"
#include "ImageBuffer.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace ip {

	/// 파이프라인 한 단계의 실행 결과.
	struct StepResult
	{
		std::string filterName;  ///< 적용한 필터 이름 (예: "adaptive:31:10")
		double elapsedMs;        ///< 처리 시간 (밀리초)
	};

	class FilterPipeline
	{
	public:
		/**
		 * @param expectedCount 추가될 필터의 예상 개수. 내부 목록의 공간을 미리 확보한다. (0 이면 확보하지 않음)
		 */
		explicit FilterPipeline(std::size_t expectedCount = 0);

		/**
		 * @brief 파이프라인 끝에 필터를 추가한다. (소유권 이전)
		 * @throws FilterError filter 가 nullptr 인 경우.
		 */
		void addFilter(std::unique_ptr<FilterBase> filter);

		/**
		 * @brief 추가된 순서대로 모든 필터를 이미지에 적용한다.
		 * @return 단계별 실행 결과 (필터 이름, 처리 시간).
		 * @throws FilterError 파이프라인이 비어 있거나 필터 적용에 실패한 경우. 실패 이후 단계는 실행하지 않는다.
		 */
		std::vector<StepResult> run(ImageBuffer& image) const;

		std::size_t size() const noexcept { return m_filters.size(); }
		bool empty() const noexcept { return m_filters.empty(); }

	private:
		std::vector<std::unique_ptr<FilterBase>> m_filters;
	};

} // namespace ip
