#pragma once

#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace test {
    inline void check(bool condition, std::string_view message) {
        if (!condition) throw std::runtime_error(std::string(message));
    }

    inline void checkNear(double actual, double expected, double tolerance,
                          std::string_view message) {
        if (!std::isfinite(actual) || !std::isfinite(expected) ||
            !std::isfinite(tolerance) || tolerance < 0.0 ||
            std::abs(actual - expected) > tolerance) {
            std::ostringstream detail;
            detail << std::setprecision(17) << message << ": expected "
                   << expected << ", got " << actual << " (absolute tolerance "
                   << tolerance << ')';
            throw std::runtime_error(detail.str());
        }
    }

    template<class Exception, class Function>
    void checkThrows(Function&& function, std::string_view message) {
        try {
            std::forward<Function>(function)();
        } catch (const Exception&) {
            return;
        } catch (...) {
            throw std::runtime_error(std::string(message) + ": wrong exception type");
        }
        throw std::runtime_error(std::string(message) + ": no exception thrown");
    }

    class Suite {
        int passed = 0;
        int failed = 0;
    public:
        template<class Function>
        void run(std::string_view name, Function&& function) {
            try {
                std::forward<Function>(function)();
                ++passed;
                std::cout << "[PASS] " << name << '\n';
            } catch (const std::exception& error) {
                ++failed;
                std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
            } catch (...) {
                ++failed;
                std::cerr << "[FAIL] " << name << ": unknown exception\n";
            }
        }
        int finish() const {
            std::cout << passed << " passed, " << failed << " failed\n";
            return failed == 0 ? 0 : 1;
        }
    };
}
