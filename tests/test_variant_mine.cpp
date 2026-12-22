#include "../src/modules/individual/variant_tests.hpp"
#include <iostream>

int main() {
    int passed = 0;
    const auto tests = TaskVariant::runTests();
    for (const auto& test : tests) {
        if (test.second) ++passed;
        std::cout << (test.second ? "PASS " : "FAIL ")
                  << test.first << '\n';
    }
    std::cout << "TOTAL " << tests.size()
              << " PASSED " << passed
              << " FAILED " << tests.size()-passed << '\n';
    auto direct = TaskVariant::calculate(TaskVariant::parse(
        TaskVariant::body(10000, 90, 10, 2)));
    auto reverse = TaskVariant::calculate(TaskVariant::parse(
        TaskVariant::body(10000, 90, 10, 75, 2)));
    std::cout << "DIRECT " << TaskVariant::to_json(direct) << '\n';
    std::cout << "INVERSE " << TaskVariant::to_json(reverse) << '\n';
    return passed == static_cast<int>(tests.size()) ? 0 : 1;
}
