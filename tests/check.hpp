// The smallest test helper that does the job: CHECK counts and reports, a test is a function listed in main().
#pragma once

#include <cstdio>

inline int g_checks = 0, g_failed = 0;

#define CHECK(what)                                                                                                    \
    do {                                                                                                               \
        ++g_checks;                                                                                                    \
        if (!(what)) {                                                                                                 \
            ++g_failed;                                                                                                \
            std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #what);                                              \
        }                                                                                                              \
    } while (0)
