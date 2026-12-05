/**
 * @file main.cpp
 * @brief ImageProcessor 진입점.
 *
 * CLI 파싱 → 필터 생성 및 파이프라인 구성 → BMP 로드 → 필터 적용 → BMP 저장 순서로 동작한다.
 * 각 단계의 실패는 예외 종류별로 받아 서로 다른 종료 코드로 끝낸다.
 */

#include "BmpParser.h"
#include "CommandLineParser.h"
#include "Exceptions.h"
#include "FilterFactory.h"
#include "FilterPipeline.h"
#include "ImageBuffer.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    try {
        // ── CLI 인자 파싱 ───────────────────────────────────────
        const ip::ProgramOptions options = ip::CommandLineParser::parse(argc, argv);

        // ── 파이프라인 구성 ─────────────────────────────────────
        // 이미지를 읽기 전에 모든 필터 명세를 검증한다. (잘못된 명세는 파일을 읽기 전에 실패)
        ip::FilterPipeline pipeline(options.filterSpecs.size());
        for (const std::string& spec : options.filterSpecs) {
            pipeline.addFilter(ip::FilterFactory::create(spec));
        }

        // ── BMP 로드 ────────────────────────────────────────────
        ip::ImageBuffer image = ip::BmpParser::loadFromFile(options.inputPath);
        std::cout << "Loaded: " << image.width() << " x " << image.height() << "\n";

        // ── 필터 적용 ───────────────────────────────────────────
        for (const ip::StepResult& step : pipeline.run(image)) {
            std::cout << "Applied: " << step.filterName << " (" << step.elapsedMs << " ms)\n";
        }

        // ── BMP 저장 ────────────────────────────────────────────
        ip::BmpParser::saveToFile(options.outputPath, image);
        std::cout << "Saved:  " << options.outputPath << "\n";
        return 0;
    }
    catch (const ip::ArgumentError& e) {
        std::cerr << e.what() << "\n\n";
        ip::CommandLineParser::printUsage(argc > 0 ? argv[0] : "ImageProcessor");
        return 4;
    }
    catch (const ip::BmpParseError& e) {
        std::cerr << e.what() << std::endl;
        return 2;
    }
    catch (const ip::FilterError& e) {
        std::cerr << e.what() << std::endl;
        return 3;
    }
    catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        return 1;
    }
}
