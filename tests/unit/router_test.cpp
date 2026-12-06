#include <gtest/gtest.h>

#include <moji/exceptions.h>
#include <moji/router.h>

namespace {

moji::Handler noop_handler() {
    return moji::SyncHandler{[](moji::Context&) {}};
}

TEST(RouterTest, MatchesStaticRoutesAndMethods) {
    moji::Router router;
    router.add_route("GET", "/", noop_handler());
    router.add_route("GET", "/health", noop_handler());
    router.add_route("POST", "/users", noop_handler());

    EXPECT_TRUE(router.match("GET", "/").has_value());
    EXPECT_TRUE(router.match("GET", "/health").has_value());
    EXPECT_TRUE(router.match("POST", "/users").has_value());

    EXPECT_FALSE(router.match("POST", "/health").has_value());
    EXPECT_FALSE(router.match("GET", "/missing").has_value());
}

TEST(RouterTest, CapturesRouteParameters) {
    moji::Router router;
    router.add_route("GET", "/users/:id", noop_handler());
    router.add_route("GET", "/orgs/:org/repos/:repo", noop_handler());

    const auto user_match = router.match("GET", "/users/42");
    ASSERT_TRUE(user_match.has_value());
    EXPECT_EQ(user_match->params.at("id"), "42");

    const auto repo_match = router.match("GET", "/orgs/acme/repos/moji");
    ASSERT_TRUE(repo_match.has_value());
    EXPECT_EQ(repo_match->params.at("org"), "acme");
    EXPECT_EQ(repo_match->params.at("repo"), "moji");
}

TEST(RouterTest, FirstRegisteredRouteWins) {
    moji::Router router;
    router.add_route("GET", "/users/me", noop_handler());
    router.add_route("GET", "/users/:id", noop_handler());

    const auto me_match = router.match("GET", "/users/me");
    ASSERT_TRUE(me_match.has_value());
    EXPECT_EQ(me_match->handler, &router.routes()[0].handler);
    EXPECT_TRUE(me_match->params.empty());

    const auto id_match = router.match("GET", "/users/123");
    ASSERT_TRUE(id_match.has_value());
    EXPECT_EQ(id_match->handler, &router.routes()[1].handler);
    EXPECT_EQ(id_match->params.at("id"), "123");
}

TEST(RouterTest, IgnoresTrailingAndRepeatedSlashes) {
    moji::Router router;
    router.add_route("GET", "/", noop_handler());
    router.add_route("GET", "/users/:id", noop_handler());

    EXPECT_TRUE(router.match("GET", "///").has_value());

    const auto match = router.match("GET", "//users///99/");
    ASSERT_TRUE(match.has_value());
    EXPECT_EQ(match->params.at("id"), "99");
}

TEST(RouterTest, DecodesPercentEncodedRouteParameters) {
    moji::Router router;
    router.add_route("GET", "/files/:name", noop_handler());

    const auto slash_match = router.match("GET", "/files/a%2Fb");
    ASSERT_TRUE(slash_match.has_value());
    EXPECT_EQ(slash_match->params.at("name"), "a/b");

    const auto plus_match = router.match("GET", "/files/c++");
    ASSERT_TRUE(plus_match.has_value());
    EXPECT_EQ(plus_match->params.at("name"), "c++");

    EXPECT_THROW((void)router.match("GET", "/files/%ZZ"), moji::BadRequest);
}

} // namespace
