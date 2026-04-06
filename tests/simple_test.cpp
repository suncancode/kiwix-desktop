// simple_test.cpp
#include <gtest/gtest.h>
#include <gmock/gmock.h>
// #include <QDir>
// #include <QSet>

/**
 * TEST CASE ID   : TC-CM-001
 * DESCRIPTION
 *   Simple test to verify gtest setup works.
 * PASS CRITERIA
 *   Test passes
 */
TEST(SimpleTest, SetupWorks) {
    EXPECT_EQ(1, 1);
}