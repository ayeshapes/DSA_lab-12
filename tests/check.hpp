#pragma once

#include "relay_core.hpp"

#include <iostream>
#include <string>
#include <vector>

inline int g_checks = 0;
inline int g_failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::cerr << "FAIL " << __FILE__ << ':' << __LINE__ << ": " #cond "\n"; \
        }                                                                        \
    } while (0)

inline int finishChecks(const char* name) {
    std::cout << name << ": " << (g_checks - g_failures) << "/" << g_checks
              << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}

// "B3,C3,D3" style listing of a route.
inline std::string routeText(const std::vector<relay::Cell>& cells) {
    std::string text;
    for (std::size_t i = 0; i < cells.size(); ++i) {
        if (i) text += ',';
        text += relay::cellName(cells[i]);
    }
    return text;
}
