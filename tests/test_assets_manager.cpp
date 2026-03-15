//
// Created by divmone on 3/4/2026.
//

#include <gtest/gtest.h>
#include "mml.h"

TEST(mmlTest, add) {
    mml::vec3 v1{0,0,0};
    mml::vec3 v2{1,1,1};
    mml::vec3 v3 = v1 + v2;
    EXPECT_FLOAT_EQ(v3.x, 1);
    EXPECT_FLOAT_EQ(v3.y, 1);
    EXPECT_FLOAT_EQ(v3.z, 1);
}

TEST(mmlTest, dot) {
    mml::vec3 v1{0,0,0};
    mml::vec3 v2{1,1,1};
    auto dot = mml::dot(v1, v2);
    EXPECT_FLOAT_EQ(dot, 0);
}

