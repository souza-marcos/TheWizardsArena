#pragma once

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

inline void Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct TestCase
{
    std::string_view name;
    void (*run)();
};

template <std::size_t N>
int RunTest(int argc, char** argv, const TestCase (&cases)[N])
{
    if (argc == 2) {
        for (const auto& test : cases) {
            if (test.name != argv[1])
                continue;
            try {
                test.run();
                return 0;
            } catch (const std::exception& e) {
                std::cerr << test.name << ": " << e.what() << '\n';
                return 1;
            }
        }
    }

    std::cerr << "Pass the name of a test case.\n";
    return 1;
}
