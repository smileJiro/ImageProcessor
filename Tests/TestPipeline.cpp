/**
 * @file TestPipeline.cpp
 * @brief 필터 생성과 연결 테스트: FilterFactory, CommandLineParser, FilterPipeline.
 */

#include "TestFramework.h"
#include "TestHelpers.h"

#include "CommandLineParser.h"
#include "Exceptions.h"
#include "FilterBrightnessContrast.h"
#include "FilterFactory.h"
#include "FilterPipeline.h"
#include "FilterThreshold.h"

#include <memory>
#include <string>
#include <vector>

using namespace ip;

namespace {

	/// 문자열 목록을 argv 로 넘겨 파싱한다. (argv[0] 은 실행 파일 이름)
	ProgramOptions parseArgs(std::vector<std::string> args)
	{
		args.insert(args.begin(), "ImageProcessor.exe");
		std::vector<char*> argv;
		for (std::string& arg : args) {
			argv.push_back(arg.data());
		}
		return CommandLineParser::parse(static_cast<int>(argv.size()), argv.data());
	}

} // namespace

// ── FilterFactory ──────────────────────────────────────────

TEST(FilterFactory, CreatesEveryRegisteredFilterWithDefaults)
{
	CHECK_EQ(FilterFactory::create("grayscale")->name(), std::string("grayscale"));
	CHECK_EQ(FilterFactory::create("threshold")->name(), std::string("threshold:90"));
	CHECK_EQ(FilterFactory::create("adaptive")->name(), std::string("adaptive:31:10"));
	CHECK_EQ(FilterFactory::create("brightness")->name(), std::string("brightness:0:100"));
	CHECK_EQ(FilterFactory::create("convolution")->name(), std::string("convolution:3"));
	CHECK_EQ(FilterFactory::create("sharpen")->name(), std::string("sharpen:100:3"));
}

TEST(FilterFactory, ParsesParametersInOrder)
{
	CHECK_EQ(FilterFactory::create("threshold:128")->name(), std::string("threshold:128"));
	CHECK_EQ(FilterFactory::create("adaptive:15")->name(), std::string("adaptive:15:10"));  // 뒤쪽은 기본값
	CHECK_EQ(FilterFactory::create("adaptive:29:15")->name(), std::string("adaptive:29:15"));
	CHECK_EQ(FilterFactory::create("brightness:-30:150")->name(), std::string("brightness:-30:150"));
	CHECK_EQ(FilterFactory::create("convolution:5")->name(), std::string("convolution:5"));
	CHECK_EQ(FilterFactory::create("sharpen:50:7")->name(), std::string("sharpen:50:7"));  // amount, kernel 순서
}

TEST(FilterFactory, RejectsUnknownOrEmptySpec)
{
	CHECK_THROWS(FilterFactory::create(""), FilterError);
	CHECK_THROWS(FilterFactory::create("blur"), FilterError);
	CHECK_THROWS(FilterFactory::create("Grayscale"), FilterError);  // 대소문자 구분
}

TEST(FilterFactory, RejectsTooManyParameters)
{
	CHECK_THROWS(FilterFactory::create("grayscale:1"), FilterError);
	CHECK_THROWS(FilterFactory::create("threshold:1:2"), FilterError);
	CHECK_THROWS(FilterFactory::create("adaptive:31:10:5"), FilterError);
	CHECK_THROWS(FilterFactory::create("sharpen:100:3:1"), FilterError);
}

TEST(FilterFactory, RejectsMalformedIntegers)
{
	CHECK_THROWS(FilterFactory::create("threshold:abc"), FilterError);
	CHECK_THROWS(FilterFactory::create("threshold:12a"), FilterError);  // 일부만 숫자
	CHECK_THROWS(FilterFactory::create("threshold:"), FilterError);     // 빈 값
	CHECK_THROWS(FilterFactory::create("threshold:99999999999"), FilterError);  // int 범위 초과
}

TEST(FilterFactory, PropagatesRangeErrorsFromFilters)
{
	CHECK_THROWS(FilterFactory::create("threshold:300"), FilterError);
	CHECK_THROWS(FilterFactory::create("adaptive:4"), FilterError);
	CHECK_THROWS(FilterFactory::create("convolution:2"), FilterError);
}

// ── CommandLineParser ──────────────────────────────────────

TEST(CommandLineParser, ParsesSingleFilter)
{
	const ProgramOptions options = parseArgs({ "-i", "in.bmp", "-o", "out.bmp", "-f", "threshold:128" });
	CHECK_EQ(options.inputPath, std::string("in.bmp"));
	CHECK_EQ(options.outputPath, std::string("out.bmp"));
	CHECK_EQ(options.filterSpecs.size(), static_cast<std::size_t>(1));
	CHECK_EQ(options.filterSpecs[0], std::string("threshold:128"));
}

TEST(CommandLineParser, AcceptsLongOptionNames)
{
	const ProgramOptions options = parseArgs({ "--input", "a.bmp", "--output", "b.bmp", "--filter", "grayscale" });
	CHECK_EQ(options.inputPath, std::string("a.bmp"));
	CHECK_EQ(options.filterSpecs[0], std::string("grayscale"));
}

TEST(CommandLineParser, SplitsAndTrimsPipeline)
{
	const ProgramOptions options =
		parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-p", " grayscale , convolution:5,adaptive:151:15 " });
	CHECK_EQ(options.filterSpecs.size(), static_cast<std::size_t>(3));
	CHECK_EQ(options.filterSpecs[0], std::string("grayscale"));
	CHECK_EQ(options.filterSpecs[1], std::string("convolution:5"));
	CHECK_EQ(options.filterSpecs[2], std::string("adaptive:151:15"));
}

TEST(CommandLineParser, RequiresInputAndOutput)
{
	CHECK_THROWS(parseArgs({ "-o", "b.bmp", "-f", "grayscale" }), ArgumentError);
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-f", "grayscale" }), ArgumentError);
}

TEST(CommandLineParser, RequiresExactlyOneOfFilterOrPipeline)
{
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp" }), ArgumentError);
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-f", "grayscale", "-p", "grayscale" }), ArgumentError);
}

TEST(CommandLineParser, RejectsMalformedArguments)
{
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-f", "grayscale", "--verbose" }), ArgumentError);
	CHECK_THROWS(parseArgs({ "-o", "b.bmp", "-f", "grayscale", "-i" }), ArgumentError);  // 값 없음
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-f", "   " }), ArgumentError);
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-f", "grayscale,threshold" }), ArgumentError);
}

TEST(CommandLineParser, RejectsEmptyPipelineEntries)
{
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-p", "grayscale,,threshold" }), ArgumentError);
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-p", "grayscale," }), ArgumentError);
	CHECK_THROWS(parseArgs({ "-i", "a.bmp", "-o", "b.bmp", "-p", "" }), ArgumentError);
}

// ── FilterPipeline ─────────────────────────────────────────

TEST(FilterPipeline, EmptyPipelineCannotRun)
{
	FilterPipeline pipeline;
	ImageBuffer image = test::makeGray(2, 2, 100);
	CHECK(pipeline.empty());
	CHECK_THROWS(pipeline.run(image), FilterError);
}

TEST(FilterPipeline, RejectsNullFilter)
{
	FilterPipeline pipeline;
	CHECK_THROWS(pipeline.addFilter(nullptr), FilterError);
	CHECK_EQ(pipeline.size(), static_cast<std::size_t>(0));
}

TEST(FilterPipeline, ReportsStepsInOrder)
{
	FilterPipeline pipeline(3);
	pipeline.addFilter(FilterFactory::create("grayscale"));
	pipeline.addFilter(FilterFactory::create("convolution:3"));
	pipeline.addFilter(FilterFactory::create("adaptive:15:10"));

	ImageBuffer image = test::makeRandom(16, 16, 12);
	const std::vector<StepResult> steps = pipeline.run(image);

	CHECK_EQ(steps.size(), static_cast<std::size_t>(3));
	CHECK_EQ(steps[0].filterName, std::string("grayscale"));
	CHECK_EQ(steps[1].filterName, std::string("convolution:3"));
	CHECK_EQ(steps[2].filterName, std::string("adaptive:15:10"));
	for (const StepResult& step : steps) {
		CHECK(step.elapsedMs >= 0.0);
	}
	CHECK(test::isBinaryGray(image));
}

TEST(FilterPipeline, EqualsApplyingFiltersOneByOne)
{
	const ImageBuffer src = test::makeRandom(24, 18, 13);
	const char* specs[] = { "grayscale", "convolution:5", "sharpen:100:3", "adaptive:9:15" };

	FilterPipeline pipeline;
	ImageBuffer expected = src;
	for (const char* spec : specs) {
		pipeline.addFilter(FilterFactory::create(spec));
		FilterFactory::create(spec)->apply(expected);
	}

	ImageBuffer actual = src;
	pipeline.run(actual);
	CHECK(test::sameImage(actual, expected));
}

TEST(FilterPipeline, OrderChangesResult)
{
	// 밝기 +100 → 임계값 128: 100 → 200 → 흰색
	FilterPipeline brightenFirst;
	brightenFirst.addFilter(std::make_unique<FilterBrightnessContrast>(100, 100));
	brightenFirst.addFilter(std::make_unique<FilterThreshold>(128));
	ImageBuffer a = test::makeGray(2, 2, 100);
	brightenFirst.run(a);
	CHECK_EQ(test::at(a, 0, 0), 255);

	// 임계값 128 → 밝기 +100: 100 → 0 → 100
	FilterPipeline thresholdFirst;
	thresholdFirst.addFilter(std::make_unique<FilterThreshold>(128));
	thresholdFirst.addFilter(std::make_unique<FilterBrightnessContrast>(100, 100));
	ImageBuffer b = test::makeGray(2, 2, 100);
	thresholdFirst.run(b);
	CHECK_EQ(test::at(b, 0, 0), 100);
}
