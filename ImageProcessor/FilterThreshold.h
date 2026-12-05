#pragma once
/**
 * @file FilterThreshold.cpp
 */

#include "FilterBase.h"

namespace ip {

	class FilterThreshold final : public FilterBase
	{
	public:
		static constexpr int DEFAULT_THRESHOLD = 90;

		explicit FilterThreshold(int threshold = DEFAULT_THRESHOLD);
		std::string name() const override { return "threshold:" + std::to_string(m_threshold); }

	protected:
		void applyImplementation(ImageBuffer& image) const override;

	private:
		int m_threshold;
	};
}

