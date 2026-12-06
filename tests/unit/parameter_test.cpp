#include <gtest/gtest.h>

#include <moji/parameter.h>

#include <cstdint>
#include <string>

namespace {

struct UnsupportedCustomType {};

TEST(ParameterTest, ParsesStringsAndBooleans) {
    const auto str = moji::detail::parse_parameter<std::string>("hello world");
    ASSERT_TRUE(str.has_value());
    EXPECT_EQ(*str, "hello world");

    for (const auto* truthy : {"true", "1", "yes", "t"}) {
        const auto parsed = moji::detail::parse_parameter<bool>(truthy);
        ASSERT_TRUE(parsed.has_value()) << truthy;
        EXPECT_TRUE(*parsed);
    }

    for (const auto* falsy : {"false", "0", "no", "f"}) {
        const auto parsed = moji::detail::parse_parameter<bool>(falsy);
        ASSERT_TRUE(parsed.has_value()) << falsy;
        EXPECT_FALSE(*parsed);
    }

    const auto bad_bool = moji::detail::parse_parameter<bool>("TRUE");
    ASSERT_FALSE(bad_bool.has_value());
    EXPECT_EQ(bad_bool.error().code, moji::ParseErrorCode::Invalid);
}

TEST(ParameterTest, ParsesNumbersAndDetectsOutOfRangeAndPartialMatches) {
    const auto ok_int = moji::detail::parse_parameter<int>("-42");
    ASSERT_TRUE(ok_int.has_value());
    EXPECT_EQ(*ok_int, -42);

    const auto ok_double = moji::detail::parse_parameter<double>("3.25");
    ASSERT_TRUE(ok_double.has_value());
    EXPECT_DOUBLE_EQ(*ok_double, 3.25);

    const auto overflow = moji::detail::parse_parameter<std::uint8_t>("300");
    ASSERT_FALSE(overflow.has_value());
    EXPECT_EQ(overflow.error().code, moji::ParseErrorCode::OutOfRange);

    for (const auto* invalid : {"", "12abc", " 12", "12 "}) {
        const auto parsed = moji::detail::parse_parameter<int>(invalid);
        ASSERT_FALSE(parsed.has_value()) << invalid;
        EXPECT_EQ(parsed.error().code, moji::ParseErrorCode::Invalid);
    }
}

TEST(ParameterTest, ReportsUnsupportedType) {
    const auto parsed = moji::detail::parse_parameter<UnsupportedCustomType>("anything");
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error().code, moji::ParseErrorCode::UnsupportedType);
}

} // namespace
