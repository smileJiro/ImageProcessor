/**
 * @file FilterPipeline.cpp
 */

#include "FilterPipeline.h"
#include "Exceptions.h"

#include <chrono>
#include <utility>

namespace ip {

	FilterPipeline::FilterPipeline(std::size_t expectedCount)
	{
		m_filters.reserve(expectedCount);
	}

	void FilterPipeline::addFilter(std::unique_ptr<FilterBase> filter)
	{
		if (!filter) {
			throw FilterError("Pipeline: cannot add a null filter");
		}
		m_filters.push_back(std::move(filter));
	}

	std::vector<StepResult> FilterPipeline::run(ImageBuffer& image) const
	{
		if (m_filters.empty()) {
			throw FilterError("Pipeline is empty");
		}

		using Clock = std::chrono::steady_clock;
		using Milliseconds = std::chrono::duration<double, std::milli>;

		std::vector<StepResult> results;
		results.reserve(m_filters.size());

		for (const std::unique_ptr<FilterBase>& filter : m_filters)
		{
			const auto start = Clock::now();
			filter->apply(image);
			const Milliseconds elapsed = Clock::now() - start;

			results.push_back({ filter->name(), elapsed.count() });
		}

		return results;
	}

} // namespace ip
