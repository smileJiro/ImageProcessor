#pragma once
/**
 * @file TestFramework.h
 * @brief 외부 라이브러리 없이 STL만으로 만든 최소 단위 테스트 프레임워크.
 *
 *   TEST(Suite, Name) { CHECK(...); CHECK_EQ(a, b); CHECK_THROWS(expr, ExceptionType); }
 *
 * TEST 는 정적 등록 객체로 테스트를 전역 목록에 추가하고, TestMain.cpp 가 전부 실행한다.
 * CHECK 계열은 실패해도 테스트를 멈추지 않고 실패 위치를 기록한다.
 */

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace test {

	struct TestCase
	{
		std::string suite;
		std::string name;
		std::function<void()> body;
	};

	inline std::vector<TestCase>& registry()
	{
		static std::vector<TestCase> tests;
		return tests;
	}

	/// 현재 실행 중인 테스트의 실패 횟수.
	inline int& currentFailures()
	{
		static int failures = 0;
		return failures;
	}

	struct Registrar
	{
		Registrar(const char* suite, const char* name, std::function<void()> body)
		{
			registry().push_back({ suite, name, std::move(body) });
		}
	};

	inline void reportFailure(const char* file, int line, const std::string& message)
	{
		++currentFailures();
		std::cout << "    FAIL " << file << "(" << line << "): " << message << "\n";
	}

	/// uint8_t 같은 문자형도 숫자로 출력되도록 변환한다.
	template <typename T>
	std::string toText(const T& value)
	{
		std::ostringstream out;
		if constexpr (std::is_integral_v<T> && sizeof(T) == 1) {
			out << static_cast<int>(value);
		}
		else {
			out << value;
		}
		return out.str();
	}

} // namespace test

#define TEST_CONCAT_INNER(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_INNER(a, b)

#define TEST(suite, name)                                                                   \
	static void TEST_CONCAT(test_##suite##_, name)();                                       \
	static const test::Registrar TEST_CONCAT(registrar_##suite##_, name)(                   \
		#suite, #name, &TEST_CONCAT(test_##suite##_, name));                                \
	static void TEST_CONCAT(test_##suite##_, name)()

#define CHECK(condition)                                                                    \
	do {                                                                                    \
		if (!(condition)) {                                                                 \
			test::reportFailure(__FILE__, __LINE__, "CHECK(" #condition ")");               \
		}                                                                                   \
	} while (0)

#define CHECK_EQ(actual, expected)                                                          \
	do {                                                                                    \
		const auto& actualValue_ = (actual);                                                \
		const auto& expectedValue_ = (expected);                                            \
		if (!(actualValue_ == expectedValue_)) {                                            \
			test::reportFailure(__FILE__, __LINE__,                                         \
				"CHECK_EQ(" #actual ", " #expected "): got " + test::toText(actualValue_) + \
				", expected " + test::toText(expectedValue_));                              \
		}                                                                                   \
	} while (0)

#define CHECK_THROWS(expression, ExceptionType)                                             \
	do {                                                                                    \
		bool caught_ = false;                                                               \
		try { (void)(expression); }                                                         \
		catch (const ExceptionType&) { caught_ = true; }                                    \
		catch (...) {}                                                                      \
		if (!caught_) {                                                                     \
			test::reportFailure(__FILE__, __LINE__,                                         \
				"CHECK_THROWS(" #expression ", " #ExceptionType ")");                       \
		}                                                                                   \
	} while (0)

#define CHECK_NO_THROW(expression)                                                          \
	do {                                                                                    \
		try { (void)(expression); }                                                         \
		catch (const std::exception& e_) {                                                  \
			test::reportFailure(__FILE__, __LINE__,                                         \
				"CHECK_NO_THROW(" #expression "): " + std::string(e_.what()));              \
		}                                                                                   \
	} while (0)
