/**
 * @file CommandLineParser.cpp
 */

#include "CommandLineParser.h"
#include "Exceptions.h"

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace ip {

namespace {
    /// argv 의 다음 인자를 안전하게 가져온다.
    std::string nextArg(int argc, char* argv[], int& i, const std::string& flag) {
        if (i + 1 >= argc) {
            throw ArgumentError(flag + ": missing value");
        }
        return argv[++i];
    }

    /// 문자열 앞뒤의 공백을 제거한다.
    std::string trim(const std::string& text) {
        const char* whitespace = " \t";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) {
            return "";
        }
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }

    /// "a, b:1 ,c" 를 { "a", "b:1", "c" } 로 나눈다. 빈 항목이 있으면 오류.
    std::vector<std::string> splitPipeline(const std::string& pipeline) {
        std::vector<std::string> specs;
        std::size_t start = 0;
        while (true) {
            const std::size_t commaPos = pipeline.find(',', start);
            const std::string spec = trim(pipeline.substr(start, commaPos - start));
            if (spec.empty()) {
                throw ArgumentError("--pipeline: empty filter at position " +
                                    std::to_string(specs.size() + 1) + " in \"" + pipeline + "\"");
            }
            specs.push_back(spec);

            if (commaPos == std::string::npos) {
                break;
            }
            start = commaPos + 1;
        }
        return specs;
    }
} // anonymous namespace

ProgramOptions CommandLineParser::parse(int argc, char* argv[]) {
    ProgramOptions options;
    std::string filterArg;
    std::string pipelineArg;
    bool hasFilter   = false;
    bool hasPipeline = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--input" || arg == "-i") {
            options.inputPath = nextArg(argc, argv, i, arg);
        }
        else if (arg == "--output" || arg == "-o") {
            options.outputPath = nextArg(argc, argv, i, arg);
        }
        else if (arg == "--filter" || arg == "-f") {
            filterArg = nextArg(argc, argv, i, arg);
            hasFilter = true;
        }
        else if (arg == "--pipeline" || arg == "-p") {
            pipelineArg = nextArg(argc, argv, i, arg);
            hasPipeline = true;
        }
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        }
        else {
            throw ArgumentError("Unknown option: " + arg);
        }
    }

    // 필수 인자 검증
    if (options.inputPath.empty()) {
        throw ArgumentError("--input is required");
    }
    if (options.outputPath.empty()) {
        throw ArgumentError("--output is required");
    }
    if (hasFilter == hasPipeline) {
        throw ArgumentError("exactly one of --filter or --pipeline is required");
    }

    // 필터 명세 목록 구성
    if (hasFilter) {
        const std::string spec = trim(filterArg);
        if (spec.empty()) {
            throw ArgumentError("--filter: empty value");
        }
        if (spec.find(',') != std::string::npos) {
            throw ArgumentError("--filter: takes a single filter (use --pipeline for \"" + spec + "\")");
        }
        options.filterSpecs.push_back(spec);
    }
    else {
        options.filterSpecs = splitPipeline(pipelineArg);
    }

    return options;
}

void CommandLineParser::printUsage(const std::string& exeName) {
    std::cout
        << "Usage:\n"
        << "  " << exeName << " --input <path> --output <path> --filter <spec>\n"
        << "  " << exeName << " --input <path> --output <path> --pipeline <spec,spec,...>\n\n"
        << "Options:\n"
        << "  -i, --input    <path>   Input BMP file (24-bit, uncompressed)\n"
        << "  -o, --output   <path>   Output BMP file\n"
        << "  -f, --filter   <spec>   Single filter to apply (e.g. grayscale, threshold:128)\n"
        << "  -p, --pipeline <specs>  Comma-separated filters applied in order\n"
        << "  -h, --help              Show this message\n\n"
        << "Filters:\n"
        << "  grayscale\n"
        << "  threshold[:value]                    value 0~255\n"
        << "  adaptive[:blockSize[:offset]]        blockSize odd >= 3, offset 0~255\n"
        << "  brightness[:brightness[:contrast%]]  brightness -255~255, contrast 0~500\n"
        << "  convolution[:kernel]                 kernel odd >= 1\n"
        << "  sharpen[:amount%[:kernel]]           amount 0~1000, kernel odd >= 3\n\n"
        << "Examples:\n"
        << "  " << exeName << " -i input.bmp -o result.bmp -f grayscale\n"
        << "  " << exeName << " -i input.bmp -o result.bmp -f threshold:128\n"
        << "  " << exeName << " -i input.bmp -o result.bmp -p \"grayscale,adaptive:31:10\"\n";
}

} // namespace ip
