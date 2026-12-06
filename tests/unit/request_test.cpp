#include <gtest/gtest.h>

#include <moji/exceptions.h>
#include <moji/request.h>

#include <string>

namespace {

TEST(RequestTest, ParsesTargetPathAndQueryParameters) {
    moji::Request req;
    req.set_target("/search/books?q=hello+world&plus=%2B&page=2&page=3&empty=&bare");

    EXPECT_EQ(req.path(), "/search/books");
    EXPECT_EQ(req.query("q"), "hello world");
    EXPECT_EQ(req.query("plus"), "+");
    EXPECT_EQ(req.query("page"), "3");
    EXPECT_EQ(req.query("empty"), "");
    EXPECT_FALSE(req.query("bare").has_value());
    EXPECT_FALSE(req.query("missing").has_value());
}

TEST(RequestTest, AcceptsAsteriskAndRejectsMalformedTargets) {
    moji::Request req;
    req.set_target("*");
    EXPECT_EQ(req.path(), "*");

    EXPECT_THROW(req.set_target("not-a-valid-target"), moji::BadRequest);
    EXPECT_THROW(req.set_target("/bad%ZZ"), moji::BadRequest);
}

TEST(RequestTest, ConvertsQueryParameters) {
    moji::Request req;
    req.set_target("/items?limit=25&ratio=1.5&active=yes&disabled=f&bad=abc&empty=");

    EXPECT_EQ(req.query<int>("limit"), 25);
    EXPECT_DOUBLE_EQ(req.query<double>("ratio").value(), 1.5);
    EXPECT_EQ(req.query<bool>("active"), true);
    EXPECT_EQ(req.query<bool>("disabled"), false);
    EXPECT_EQ(req.query_or<int>("missing", 10), 10);
    EXPECT_EQ(req.query_or<int>("limit", 10), 25);

    EXPECT_THROW((void)req.query<int>("bad"), moji::BadRequest);
    EXPECT_THROW((void)req.query<int>("empty"), moji::BadRequest);
    EXPECT_THROW((void)req.query_or<int>("bad", 10), moji::BadRequest);
}

TEST(RequestTest, ReadsAndConvertsRouteParameters) {
    moji::Request req;
    req.set_route_params({{"id", "42"}, {"flag", "true"}, {"bad", "12x"}});

    EXPECT_EQ(req.param("id"), "42");
    EXPECT_EQ(req.param<int>("id"), 42);
    EXPECT_TRUE(req.param<bool>("flag"));

    EXPECT_THROW((void)req.param("missing"), moji::BadRequest);
    EXPECT_THROW((void)req.param<int>("bad"), moji::BadRequest);
}

TEST(RequestTest, ManagesHeadersCaseInsensitively) {
    moji::Request req;
    req.add_header("Content-Type", "application/json");
    req.add_header("X-Custom", "one");

    EXPECT_TRUE(req.has_header("content-type"));
    EXPECT_EQ(req.get_header("CONTENT-TYPE"), "application/json");
    EXPECT_FALSE(req.has_header("Authorization"));
    EXPECT_EQ(req.get_header("Authorization"), "");

    req.set_header("x-custom", "two");
    EXPECT_EQ(req.get_header("X-Custom"), "two");
    EXPECT_EQ(req.headers().size(), 2u);
}

TEST(RequestTest, ParsesJsonBody) {
    moji::Request req;
    req.set_body(R"({"name":"Ada","age":36})");

    const auto parsed = req.try_json();
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ((*parsed)["name"].as<std::string>(), "Ada");
    EXPECT_EQ((*parsed)["age"].as<int>(), 36);

    req.set_body("{invalid");
    EXPECT_FALSE(req.try_json().has_value());
    EXPECT_THROW((void)req.json(), moji::BadRequest);
}

} // namespace
