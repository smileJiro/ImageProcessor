#pragma once
/**
 * @file TestHelpers.h
 * @brief 테스트용 이미지 생성·비교 도우미.
 */

#include "ImageBuffer.h"

#include <cstdint>
#include <cstring>
#include <random>

namespace test {

	/// 모든 픽셀을 같은 BGR 값으로 채운 이미지.
	inline ip::ImageBuffer makeSolid(int width, int height, std::uint8_t b, std::uint8_t g, std::uint8_t r)
	{
		ip::ImageBuffer image(width, height);
		for (int y = 0; y < height; ++y) {
			std::uint8_t* row = image.rowPtr(y);
			for (int x = 0; x < width; ++x) {
				row[x * 3 + 0] = b;
				row[x * 3 + 1] = g;
				row[x * 3 + 2] = r;
			}
		}
		return image;
	}

	/// 모든 채널이 같은 값인 회색 이미지.
	inline ip::ImageBuffer makeGray(int width, int height, std::uint8_t value)
	{
		return makeSolid(width, height, value, value, value);
	}

	/// 시드가 고정된 무작위 이미지. (재현 가능)
	inline ip::ImageBuffer makeRandom(int width, int height, unsigned seed)
	{
		ip::ImageBuffer image(width, height);
		std::mt19937 rng(seed);
		std::uniform_int_distribution<int> dist(0, 255);
		for (std::size_t i = 0; i < image.dataSize(); ++i) {
			image.data()[i] = static_cast<std::uint8_t>(dist(rng));
		}
		return image;
	}

	inline void setPixel(ip::ImageBuffer& image, int x, int y, std::uint8_t b, std::uint8_t g, std::uint8_t r)
	{
		std::uint8_t* p = image.rowPtr(y) + x * 3;
		p[0] = b;
		p[1] = g;
		p[2] = r;
	}

	/// (x, y) 픽셀의 채널 값. channel: 0=B, 1=G, 2=R
	inline int at(const ip::ImageBuffer& image, int x, int y, int channel = 0)
	{
		return image.rowPtr(y)[x * 3 + channel];
	}

	inline bool sameImage(const ip::ImageBuffer& a, const ip::ImageBuffer& b)
	{
		return a.width() == b.width() && a.height() == b.height() &&
			std::memcmp(a.data(), b.data(), a.dataSize()) == 0;
	}

	/// 모든 픽셀이 0 또는 255 이고 세 채널 값이 같은지. (이진화 결과 검사)
	inline bool isBinaryGray(const ip::ImageBuffer& image)
	{
		for (int y = 0; y < image.height(); ++y) {
			for (int x = 0; x < image.width(); ++x) {
				const int b = at(image, x, y, 0);
				if ((b != 0 && b != 255) || b != at(image, x, y, 1) || b != at(image, x, y, 2)) {
					return false;
				}
			}
		}
		return true;
	}

} // namespace test
