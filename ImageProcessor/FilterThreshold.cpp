/**
 * @file FilterThreshold.cpp
 */

#include "FilterThreshold.h"
#include "Exceptions.h"
#include "PixelUtils.h"

#include <cstdint>
#include <string>

namespace ip {
    FilterThreshold::FilterThreshold(int threshold)
        : m_threshold(threshold)
    {
        if (!pixel::isInChannelRange(threshold)) {
            throw FilterError(
                "threshold: value must be in [0, 255] (got " + std::to_string(threshold) + ")"
            );
        }
    }

    void FilterThreshold::applyImplementation(ImageBuffer& image) const
    {
        const int width = image.width();
        const int height = image.height();

        for (int y = 0; y < height; ++y) {
            std::uint8_t* rowPtr = image.rowPtr(y);

            for (int x = 0; x < width; ++x) {
                std::uint8_t* pixelPtr = rowPtr + x * ImageBuffer::CHANNELS;

                // ImageBuffer 의 채널 순서는 B, G, R 이다.
                const std::uint8_t luma = pixel::computeLuma(pixelPtr[0], pixelPtr[1], pixelPtr[2]);
                const std::uint8_t binary = (luma > m_threshold) ? 255 : 0;
                pixelPtr[0] = binary;
                pixelPtr[1] = binary;
                pixelPtr[2] = binary;
            }
        }

    }
}// namespace ip
