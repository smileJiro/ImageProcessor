/**
 * @file FilterFactory.cpp
 */

#include "FilterFactory.h"
#include "Exceptions.h"
#include "FilterAdaptiveThreshold.h"
#include "FilterBrightnessContrast.h"
#include "FilterGrayscale.h"
#include "FilterThreshold.h"
#include "FilterConvolution.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace ip {

	namespace {

		/// 명세에서 이름 뒤에 오는 파라미터 문자열 목록. ("threshold:90" → { "90" })
		using FilterParams = std::vector<std::string>;

		/// 파라미터 목록을 받아 필터를 생성하는 함수 타입.
		using FilterCreator = std::unique_ptr<FilterBase>(*)(const FilterParams& params);

		/// 명세 문자열을 ':' 기준으로 나눈다. 첫 조각은 이름, 나머지는 파라미터.
		std::vector<std::string> splitSpec(const std::string& spec)
		{
			std::vector<std::string> tokens;
			std::size_t start = 0;
			while (true)
			{
				const std::size_t colonPos = spec.find(':', start);
				tokens.push_back(spec.substr(start, colonPos - start));
				if (colonPos == std::string::npos) {
					break;
				}
				start = colonPos + 1;
			}
			return tokens;
		}

		/// 파라미터가 허용 개수보다 많으면 오류.
		void requireMaxParams(const std::string& filterName, const FilterParams& params, std::size_t maxCount)
		{
			if (params.size() > maxCount) {
				throw FilterError(filterName + ": too many parameters (max " + std::to_string(maxCount) +
					", got " + std::to_string(params.size()) + ")");
			}
		}

		/// index 번째 파라미터를 정수로 파싱한다. 파라미터가 없으면 기본값을 사용한다.
		int parseIntParam(const std::string& filterName, const FilterParams& params, std::size_t index, int defaultValue)
		{
			if (index >= params.size()) {
				return defaultValue;
			}

			const std::string& text = params[index];
			std::size_t parsedLength = 0;
			int value = 0;
			try {
				value = std::stoi(text, &parsedLength);
			}
			catch (const std::exception&) {
				throw FilterError(filterName + ": invalid integer parameter (got \"" + text + "\")");
			}
			if (parsedLength != text.size()) {
				throw FilterError(filterName + ": invalid integer parameter (got \"" + text + "\")");
			}
			return value;
		}

		std::unique_ptr<FilterBase> createGrayscale(const FilterParams& params)
		{
			requireMaxParams("grayscale", params, 0);
			return std::make_unique<FilterGrayscale>();
		}

		std::unique_ptr<FilterBase> createThreshold(const FilterParams& params)
		{
			requireMaxParams("threshold", params, 1);
			return std::make_unique<FilterThreshold>(
				parseIntParam("threshold", params, 0, FilterThreshold::DEFAULT_THRESHOLD));
		}

		std::unique_ptr<FilterBase> createAdaptive(const FilterParams& params)
		{
			requireMaxParams("adaptive", params, 2);
			return std::make_unique<FilterAdaptiveThreshold>(
				parseIntParam("adaptive", params, 0, FilterAdaptiveThreshold::DEFAULT_BLOCK_SIZE),
				parseIntParam("adaptive", params, 1, FilterAdaptiveThreshold::DEFAULT_OFFSET));
		}

		std::unique_ptr<FilterBase> createBrightness(const FilterParams& params)
		{
			requireMaxParams("brightness", params, 2);
			return std::make_unique<FilterBrightnessContrast>(
				parseIntParam("brightness", params, 0, FilterBrightnessContrast::DEFAULT_BRIGHTNESS),
				parseIntParam("brightness", params, 1, FilterBrightnessContrast::DEFAULT_CONTRAST));
		}

		std::unique_ptr<FilterBase> createConvolution(const FilterParams& params)
		{
			requireMaxParams("convolution", params, 1);
			return std::make_unique<FilterConvolution>(
				FilterConvolution::Mode::Blur,
				parseIntParam("convolution", params, 0, FilterConvolution::DEFAULT_KERNEL_SIZE));
		}

		/// "sharpen:amount:kernel" — amount 는 퍼센트(100 = 1.0배). FilterConvolution 의 샤프닝 모드.
		std::unique_ptr<FilterBase> createSharpen(const FilterParams& params)
		{
			requireMaxParams("sharpen", params, 2);
			return std::make_unique<FilterConvolution>(
				FilterConvolution::Mode::Sharpen,
				parseIntParam("sharpen", params, 1, FilterConvolution::DEFAULT_KERNEL_SIZE),
				parseIntParam("sharpen", params, 0, FilterConvolution::DEFAULT_SHARPEN_AMOUNT));
		}

		/// 필터 이름 → 생성 함수 등록 테이블. 새 필터는 생성 함수를 만들고 여기에 한 줄만 추가한다.
		const std::unordered_map<std::string, FilterCreator>& registry()
		{
			static const std::unordered_map<std::string, FilterCreator> table = {
				{ "grayscale",  &createGrayscale  },
				{ "threshold",  &createThreshold  },
				{ "adaptive",   &createAdaptive   },
				{ "brightness", &createBrightness },
				{ "convolution", &createConvolution },
				{ "sharpen",    &createSharpen    },
			};
			return table;
		}

	} // anonymous namespace

	std::unique_ptr<FilterBase> FilterFactory::create(const std::string& spec)
	{
		if (spec.empty()) {
			throw FilterError("Empty filter specification");
		}

		// 1. "이름:파라미터:..." 분리
		const std::vector<std::string> tokens = splitSpec(spec);
		const std::string name = tokens.front();
		const FilterParams params(tokens.begin() + 1, tokens.end());

		// 2. 등록 테이블에서 생성 함수 조회
		const auto& table = registry();
		const auto found = table.find(name);
		if (found == table.end()) {
			throw FilterError("Unknown filter: " + name);
		}

		return found->second(params);
	}

} // namespace ip