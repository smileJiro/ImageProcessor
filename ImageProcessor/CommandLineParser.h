#pragma once

/**
 * @file CommandLineParser.h
 * @brief 커맨드라인 인자 파싱.
 *
 * 기본 옵션(--input, --output, --filter)에 더해 고급 옵션 --pipeline 을 파싱한다.
 * --filter 와 --pipeline 은 둘 중 하나만 지정하며, 어느 쪽이든 결과는
 * 적용 순서대로 정리된 필터 명세 목록(ProgramOptions::filterSpecs)이 된다.
 */

#include <string>
#include <vector>

namespace ip {

/// 파싱 결과를 담는 단순 구조체.
struct ProgramOptions {
    std::string inputPath;                 ///< --input  / -i
    std::string outputPath;                ///< --output / -o

    std::vector<std::string> filterSpecs;  ///< --filter / -f (1개) 또는 --pipeline / -p (쉼표로 구분한 여러 개)
};

class CommandLineParser {
public:
    CommandLineParser() = delete;  // 인스턴스화 금지 (정적 메서드만 제공)

    /**
     * @brief argv 를 파싱하여 ProgramOptions 를 반환한다.
     * @throws ArgumentError 필수 인자 누락, 알 수 없는 옵션, 형식 오류 등.
     */
    static ProgramOptions parse(int argc, char* argv[]);

    /// 사용법을 표준 출력에 출력한다.
    static void printUsage(const std::string& exeName);
};

} // namespace ip
