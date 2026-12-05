/**
 * @file FilterBase.cpp
 */

#include "FilterBase.h"
#include "Exceptions.h"

namespace ip {

	void FilterBase::apply(ImageBuffer& image) const
	{
		if (image.empty()) {
			throw FilterError(name() + ": cannot apply filter to an empty image");
		}

		applyImplementation(image);
	}

}//namespace ip