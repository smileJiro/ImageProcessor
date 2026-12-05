/**
 * @file TestMain.cpp
 * @brief 등록된 모든 테스트를 실행하고 결과를 요약한다. 하나라도 실패하면 종료 코드 1.
 *
 * 사용법: ImageProcessorTests.exe [suite]   (suite 를 주면 해당 묶음만 실행)
 */

#include "TestFramework.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
	const std::string filter = (argc > 1) ? argv[1] : "";

	int passed = 0;
	int failed = 0;

	for (const test::TestCase& tc : test::registry())
	{
		if (!filter.empty() && tc.suite != filter) {
			continue;
		}

		test::currentFailures() = 0;
		try {
			tc.body();
		}
		catch (const std::exception& e) {
			test::reportFailure(__FILE__, __LINE__, "unexpected exception: " + std::string(e.what()));
		}
		catch (...) {
			test::reportFailure(__FILE__, __LINE__, "unexpected non-std exception");
		}

		const bool ok = (test::currentFailures() == 0);
		std::cout << (ok ? "[ PASS ] " : "[ FAIL ] ") << tc.suite << "." << tc.name << "\n";
		(ok ? passed : failed)++;
	}

	std::cout << "\n" << passed << " passed, " << failed << " failed (total " << (passed + failed) << ")\n";
	return (failed == 0) ? 0 : 1;
}
