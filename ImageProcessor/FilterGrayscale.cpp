/**
 * @file FilterGrayscale.cpp
 */

#include "FilterGrayscale.h"
#include "PixelUtils.h"

#include <cstdint>

namespace ip {

	void FilterGrayscale::applyImplementation(ImageBuffer& image) const
	{
		const int width = image.width();
		const int height = image.height();

		for (int y = 0; y < height; ++y)
		{
			std::uint8_t* rowPtr = image.rowPtr(y);

			for (int x = 0; x < width; ++x)
			{
				std::uint8_t* pixelPtr = rowPtr + x * ImageBuffer::CHANNELS;

				const std::uint8_t gray = pixel::computeLuma(pixelPtr[0], pixelPtr[1], pixelPtr[2]);
				pixelPtr[0] = gray;
				pixelPtr[1] = gray;
				pixelPtr[2] = gray;
			}
		}
	}

}


