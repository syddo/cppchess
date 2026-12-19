#include "version.hpp"

#include <string_view>

#include <gtest/gtest.h>

namespace {

TEST(Version, NotEmpty) {
  EXPECT_FALSE(chess::version().empty());
}

TEST(Version, EqualsProjectVersion) {
  EXPECT_TRUE(chess::version() == std::string_view{"0.1.0"});
}

}  // namespace
