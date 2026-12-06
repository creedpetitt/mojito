#include <gtest/gtest.h>

#include <moji/exceptions.h>
#include <moji/json.h>

#include <cstdint>
#include <limits>
#include <string>

namespace {

TEST(JsonTest, ParsesValidAndRejectsInvalidJson) {
    const auto valid = moji::Json::parse(R"({"name":"Ada","active":true,"scores":[10,20]})");
    ASSERT_TRUE(valid.has_value());
    EXPECT_TRUE(valid->is_object());
    EXPECT_EQ((*valid)["name"].as<std::string>(), "Ada");
    EXPECT_TRUE((*valid)["active"].as<bool>());
    EXPECT_EQ((*valid)["scores"][1].as<int>(), 20);

    const auto invalid = moji::Json::parse("{not valid");
    ASSERT_FALSE(invalid.has_value());
    EXPECT_EQ(invalid.error().code, moji::ParseErrorCode::Invalid);
}

TEST(JsonTest, ConstructsAndMutatesObjectsAndArrays) {
    moji::Json obj{
        {"name", "Grace"},
        {"count", 3},
        {"roles", moji::Json::array("reader", "editor")}
    };

    EXPECT_TRUE(obj.is_object());
    EXPECT_TRUE(obj.has("name"));
    EXPECT_FALSE(obj.has("missing"));
    EXPECT_EQ(obj.size(), 3u);
    EXPECT_FALSE(obj.empty());

    obj.set("name", "Ada");
    obj.set("extra", nullptr);
    EXPECT_EQ(obj["name"].as<std::string>(), "Ada");
    EXPECT_TRUE(obj["extra"].is_null());
    EXPECT_TRUE(obj["missing"].is_null());
    EXPECT_TRUE(obj["roles"].is_array());
    EXPECT_EQ(obj["roles"].size(), 2u);
    EXPECT_TRUE(obj["roles"][99].is_null());
}

TEST(JsonTest, ConvertsScalarTypesAndChecksRanges) {
    const moji::Json data{
        {"flag", false},
        {"neg", -5},
        {"big", static_cast<std::int64_t>(std::numeric_limits<int>::max()) + 1},
        {"uval", 42u},
        {"ratio", 2.5},
        {"text", "hello"}
    };

    EXPECT_FALSE(data["flag"].as<bool>());
    EXPECT_EQ(data["neg"].as<int>(), -5);
    EXPECT_EQ(data["uval"].as<unsigned int>(), 42u);
    EXPECT_DOUBLE_EQ(data["ratio"].as<double>(), 2.5);
    EXPECT_EQ(static_cast<std::string>(data["text"]), "hello");
    EXPECT_EQ(static_cast<int>(data["uval"]), 42);

    EXPECT_THROW((void)data["neg"].as<unsigned int>(), moji::BadRequest);
    EXPECT_THROW((void)data["big"].as<int>(), moji::BadRequest);
    EXPECT_THROW((void)data["text"].as<int>(), moji::BadRequest);

    EXPECT_EQ(data.try_get<int>("neg"), -5);
    EXPECT_FALSE(data.try_get<int>("text").has_value());
    EXPECT_FALSE(data.try_get<int>("missing").has_value());
    EXPECT_TRUE(data["missing"].as<moji::Json>().is_null());
}

TEST(JsonTest, DumpsSerializedJson) {
    const moji::Json obj{{"ok", true}};
    const auto reparsed = moji::Json::parse(obj.dump());
    ASSERT_TRUE(reparsed.has_value());
    EXPECT_TRUE((*reparsed)["ok"].as<bool>());
}

} // namespace
