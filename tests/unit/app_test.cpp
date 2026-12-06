#include <gtest/gtest.h>

#include <moji/app.h>

#include <stdexcept>

namespace {

TEST(AppTest, StartsInConfiguringStateAndAppliesConfig) {
    const moji::Config cfg = moji::ConfigBuilder{}
        .port(9001)
        .server_name("moji-test/1.0")
        .build();

    moji::App app(cfg);
    EXPECT_EQ(app.view_state(), moji::AppState::Configuring);
    EXPECT_EQ(app.view_config().port, 9001);
    EXPECT_EQ(app.view_config().server_name, "moji-test/1.0");
}

TEST(AppTest, StopBeforeInitPreventsFurtherConfigurationOrStartup) {
    moji::App app;
    app.get("/ok", [](moji::Context& ctx) {
        ctx.response().send("ok");
    });

    app.stop();
    EXPECT_EQ(app.view_state(), moji::AppState::Stopped);

    // Calling stop() again is a no-op.
    app.stop();
    EXPECT_EQ(app.view_state(), moji::AppState::Stopped);

    EXPECT_THROW(app.get("/late", [](moji::Context&) {}), std::logic_error);
    EXPECT_THROW(app.post("/late", [](moji::Context&) {}), std::logic_error);
    EXPECT_THROW(app.put("/late", [](moji::Context&) {}), std::logic_error);
    EXPECT_THROW(app.del("/late", [](moji::Context&) {}), std::logic_error);
    EXPECT_THROW(
        app.use([](moji::Context&, moji::Next next) -> moji::Async<void> { co_await next(); }),
        std::logic_error);
    EXPECT_THROW(app.init(), std::logic_error);
}

} // namespace
