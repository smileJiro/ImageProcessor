/**
 * @file FilterConvolution.cpp
 */

#include "FilterConvolution.h"
#include "Exceptions.h"
#include "PixelUtils.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ip {

namespace {

	constexpr int CH = ImageBuffer::CHANNELS;
	constexpr int MAX_SHARPEN_AMOUNT = 1000;
	constexpr int PERCENT = 100;

	/// 분자의 부호와 관계없이 반올림하는 정수 나눗셈. (분모는 양수)
	constexpr std::int64_t divideRounded(std::int64_t numerator, std::int64_t denominator) noexcept
	{
		return (numerator >= 0)
			? (numerator + denominator / 2) / denominator
			: (numerator - denominator / 2) / denominator;
	}

	/// 길이 length 인 축에서 위치 i 의 창 [i-r, i+r] 중 이미지 안에 들어오는 칸 수.
	std::vector<std::uint32_t> buildWindowCounts(int length, int radius)
	{
		std::vector<std::uint32_t> counts(static_cast<std::size_t>(length));
		for (int i = 0; i < length; ++i)
		{
			const int lo = std::max(0, i - radius);
			const int hi = std::min(length - 1, i + radius);
			counts[static_cast<std::size_t>(i)] = static_cast<std::uint32_t>(hi - lo + 1);
		}
		return counts;
	}

	/**
	 * 분리형 이동 합으로 각 픽셀의 (2r+1)×(2r+1) 박스 합을 구하고, combine 으로 새 값을 만들어 image 에 덮어쓴다.
	 *
	 * 1) 가로 패스: 원본 → rowSums (가로 창의 합, 나누지 않음)
	 * 2) 세로 패스: rowSums → 창의 합 → combine(원본값, 합, 칸 수) → image
	 *
	 * 가로 패스가 원본을 전부 읽은 뒤에 세로 패스가 image 에 쓰므로 별도 원본 복사가 필요 없다.
	 * (세로 패스에서 각 위치의 원본값은 그 위치에 쓰기 직전에 읽으므로 아직 덮어쓰이지 않았다)
	 * 합을 나누지 않은 채 combine 에 넘기므로 반올림은 combine 안에서 한 번만 일어난다.
	 * 가장자리는 이미지 안에 있는 칸만 센다. (칸 수 = 가로 칸 수 × 세로 칸 수)
	 *
	 * @param combine (int original, std::uint64_t sum, std::uint64_t count) -> std::uint8_t
	 */
	template <typename Combine>
	void boxFilterInPlace(ImageBuffer& image, int radius, Combine combine)
	{
		const int width = image.width();
		const int height = image.height();
		const std::size_t rowValues = static_cast<std::size_t>(width) * CH;

		// --- 1) 가로 패스 ---
		// 창의 합은 최대 255 × width 이다. ImageBuffer 는 최대 1억 픽셀(예: width 1억 × height 1)을 허용하므로
		// 최악의 경우 약 255억으로 uint32 범위(약 42.9억)를 넘는다. ImageBuffer 의 상한에 맞춰 uint64 를 쓴다.
		std::vector<std::uint64_t> rowSums(rowValues * height);

		for (int y = 0; y < height; ++y)
		{
			const std::uint8_t* src = image.rowPtr(y);
			std::uint64_t* dst = rowSums.data() + rowValues * y;

			for (int c = 0; c < CH; ++c)
			{
				// x = 0 의 창 [0, r] 합으로 시작
				std::uint64_t sum = 0;
				for (int x = 0; x <= std::min(radius, width - 1); ++x) {
					sum += src[x * CH + c];
				}

				for (int x = 0; x < width; ++x)
				{
					dst[x * CH + c] = sum;

					// 창을 한 칸 오른쪽으로: [x-r, x+r] → [x-r+1, x+r+1]
					const int enter = x + radius + 1;
					const int leave = x - radius;
					if (enter < width) { sum += src[enter * CH + c]; }
					if (leave >= 0)    { sum -= src[leave * CH + c]; }
				}
			}
		}

		// --- 2) 세로 패스 ---
		// 행 단위로 내려가며 열마다 창의 합(colSums)을 갱신한다. (메모리를 행 순서로 읽어 캐시에 유리)
		// 창의 합은 최대 255 × width × height 까지 갈 수 있으므로 uint64 를 쓴다.
		const std::vector<std::uint32_t> countX = buildWindowCounts(width, radius);
		const std::vector<std::uint32_t> countY = buildWindowCounts(height, radius);
		std::vector<std::uint64_t> colSums(rowValues, 0);

		// y = 0 의 창 [0, r] 합으로 시작
		for (int y = 0; y <= std::min(radius, height - 1); ++y)
		{
			const std::uint64_t* row = rowSums.data() + rowValues * y;
			for (std::size_t i = 0; i < rowValues; ++i) {
				colSums[i] += row[i];
			}
		}

		for (int y = 0; y < height; ++y)
		{
			std::uint8_t* out = image.rowPtr(y);
			const std::uint64_t cy = countY[static_cast<std::size_t>(y)];

			for (int x = 0; x < width; ++x)
			{
				const std::uint64_t count = cy * countX[static_cast<std::size_t>(x)];
				for (int c = 0; c < CH; ++c)
				{
					const std::size_t i = static_cast<std::size_t>(x) * CH + c;
					out[i] = combine(out[i], colSums[i], count);
				}
			}

			// 창을 한 칸 아래로: [y-r, y+r] → [y-r+1, y+r+1]
			const int enter = y + radius + 1;
			const int leave = y - radius;
			if (enter < height)
			{
				const std::uint64_t* row = rowSums.data() + rowValues * enter;
				for (std::size_t i = 0; i < rowValues; ++i) { colSums[i] += row[i]; }
			}
			if (leave >= 0)
			{
				const std::uint64_t* row = rowSums.data() + rowValues * leave;
				for (std::size_t i = 0; i < rowValues; ++i) { colSums[i] -= row[i]; }
			}
		}
	}

} // namespace

	FilterConvolution::FilterConvolution(Mode mode, int kernelSize, int amount)
		: m_mode(mode)
		, m_kernelSize(kernelSize)
		, m_amount(amount)
	{
		const std::string filterName = (mode == Mode::Blur) ? "convolution" : "sharpen";
		const int minKernel = (mode == Mode::Blur) ? 1 : 3;

		if (kernelSize < minKernel || kernelSize % 2 == 0) {
			throw FilterError(filterName + ": kernel size must be an odd number >= " + std::to_string(minKernel) +
				" (got " + std::to_string(kernelSize) + ")");
		}
		if (mode == Mode::Sharpen && (amount < 0 || amount > MAX_SHARPEN_AMOUNT)) {
			throw FilterError("sharpen: amount must be in [0, " + std::to_string(MAX_SHARPEN_AMOUNT) +
				"] (got " + std::to_string(amount) + ")");
		}
	}

	std::string FilterConvolution::name() const
	{
		if (m_mode == Mode::Blur) {
			return "convolution:" + std::to_string(m_kernelSize);
		}
		return "sharpen:" + std::to_string(m_amount) + ":" + std::to_string(m_kernelSize);
	}

	void FilterConvolution::applyImplementation(ImageBuffer& image) const
	{
		const int radius = m_kernelSize / 2;

		if (m_mode == Mode::Blur)
		{
			if (radius == 0) {
				return;
			}
			// 박스 평균 = 합 / 칸 수 (반올림)
			boxFilterInPlace(image, radius,
				[](int, std::uint64_t sum, std::uint64_t count) {
					return static_cast<std::uint8_t>((sum + count / 2) / count);
				});
			return;
		}

		// 언샤프 마스크: 원본 + amount% × (원본 - 블러)
		// 블러를 반올림한 뒤 곱하면 오차가 amount 배로 커지므로, 합을 그대로 써서 한 번에 계산한다.
		//   원본 - 블러 = (원본 × 칸 수 - 합) / 칸 수
		//   결과 = 원본 + (원본 × 칸 수 - 합) × amount / (100 × 칸 수)
		const std::int64_t amount = m_amount;
		boxFilterInPlace(image, radius,
			[amount](int original, std::uint64_t sum, std::uint64_t count) {
				const std::int64_t n = static_cast<std::int64_t>(count);
				const std::int64_t detailScaled = original * n - static_cast<std::int64_t>(sum);	// 블러가 지운 경계 성분 × 칸 수
				const std::int64_t value = original + divideRounded(detailScaled * amount, PERCENT * n);
				return pixel::clampToByte(static_cast<int>(std::clamp<std::int64_t>(value, -1, 256)));
			});
	}

} // namespace ip
