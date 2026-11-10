#include "media/editor.h"
#include <gtest/gtest.h>
#include <limits>

using namespace wpsrecorder;

TEST(EditRanges, HalfOpenBounds) {
    EXPECT_TRUE(validateEditRange(2, 8, 10).isEmpty());
    EXPECT_TRUE(validateEditRange(0, 10, 10).isEmpty());
    EXPECT_FALSE(validateEditRange(5, 5, 10).isEmpty());
    EXPECT_FALSE(validateEditRange(-1, 5, 10).isEmpty());
    EXPECT_FALSE(validateEditRange(0, 10.1, 10).isEmpty());
    EXPECT_FALSE(validateEditRange(0, std::numeric_limits<double>::infinity(), 10).isEmpty());
}
