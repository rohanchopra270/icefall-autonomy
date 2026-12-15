#include <gtest/gtest.h>

// Proves the build really compiles as C++20, not an older default.
// 202002L is the value the C++20 standard defines for __cplusplus.
TEST(Toolchain, CompilesAsCpp20) {
    EXPECT_GE(__cplusplus, 202002L);
}
