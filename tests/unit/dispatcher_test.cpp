#include <gtest/gtest.h>

#include "dispatcher.h"

#include <moji/config.h>
#include <moji/exceptions.h>
#include <moji/json.h>
#include <moji/middleware.h>
#include <moji/request.h>
#include <moji/response.h>
#include <moji/router.h>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>

#include <exception>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

moji::Response run_dispatch(
    const moji::Dispatcher& dispatcher,
    moji::Request req,
    std::string_view client_ip = "127.0.0.1",
    bool keep_alive = true) {
    boost::asio::io_context io;
    std::optional<moji::Response> result;
    std::exception_ptr error;

    boost::asio::co_spawn(
        io,
        dispatcher.handle(std::move(req), client_ip, keep_alive),
        [&](std::exception_ptr ep, moji::Response res) {
            error = ep;
            if (!ep) {
                result.emplace(std::move(res));
            }
        });

    io.run();
    if (error) {
        std::rethrow_exception(error);
    }
    return std::move(*result);
}

std::string header_value(const moji::Response& res, std::string_view name) {
    for (const auto& header : res.get_headers()) {
        if (header.name == name) {
            return header.value;
        }
    }
    return {};
}

TEST(DispatcherTest, RunsMiddlewareInOrderAndDispatchesAsyncHandler) {
    moji::Router router;
    std::vector<std::string> trace;

    router.add_route("GET", "/users/:id", moji::AsyncHandler{
        [&trace](moji::Context& ctx) -> moji::Async<void> {
            trace.push_back("handler");
            const auto id = ctx.request().param<int>("id");
            const auto trace_id = ctx.request().state<std::string>("trace_id").value_or("");
            const auto ip = ctx.request().state<std::string>("client_ip").value_or("");
            ctx.response().json(moji::Json{
                {"id", id},
                {"trace_id", trace_id},
                {"client_ip", ip}
            });
            co_return;
        }
    });

    std::vector<moji::Middleware> middleware;
    middleware.push_back([&trace](moji::Context& ctx, moji::Next next) -> moji::Async<void> {
        trace.push_back("mw1:before");
        ctx.request().set_state("trace_id", std::string("req-1"));
        co_await next();
        trace.push_back("mw1:after");
    });
    middleware.push_back([&trace](moji::Context&, moji::Next next) -> moji::Async<void> {
        trace.push_back("mw2:before");
        co_await next();
        trace.push_back("mw2:after");
    });

    const moji::Config cfg = moji::ConfigBuilder{}
        .expose_client_ip(true)
        .server_name("moji-unit/1.0")
        .build();
    const moji::Dispatcher dispatcher(router, middleware, cfg);

    moji::Request req;
    req.set_method("GET");
    req.set_target("/users/77");

    const auto res = run_dispatch(dispatcher, std::move(req), "10.0.0.5", true);
    EXPECT_EQ(res.get_status(), 200);
    EXPECT_EQ(header_value(res, "Connection"), "keep-alive");
    EXPECT_EQ(header_value(res, "Server"), "moji-unit/1.0");

    const std::vector<std::string> expected_trace{
        "mw1:before", "mw2:before", "handler", "mw2:after", "mw1:after"
    };
    EXPECT_EQ(trace, expected_trace);

    const auto body = moji::Json::parse(res.get_body());
    ASSERT_TRUE(body.has_value());
    EXPECT_EQ((*body)["id"].as<int>(), 77);
    EXPECT_EQ((*body)["trace_id"].as<std::string>(), "req-1");
    EXPECT_EQ((*body)["client_ip"].as<std::string>(), "10.0.0.5");
}

TEST(DispatcherTest, ShortCircuitsMiddlewareWithoutCallingHandler) {
    moji::Router router;
    bool handler_called = false;
    router.add_route("GET", "/secret", moji::SyncHandler{
        [&handler_called](moji::Context& ctx) {
            handler_called = true;
            ctx.response().send("secret");
        }
    });

    std::vector<moji::Middleware> middleware;
    middleware.push_back([](moji::Context& ctx, moji::Next) -> moji::Async<void> {
        ctx.response().unauthorized("missing token");
        co_return;
    });

    const moji::Config cfg;
    const moji::Dispatcher dispatcher(router, middleware, cfg);

    moji::Request req;
    req.set_method("GET");
    req.set_target("/secret");

    const auto res = run_dispatch(dispatcher, std::move(req), "127.0.0.1", false);
    EXPECT_FALSE(handler_called);
    EXPECT_EQ(res.get_status(), 401);
    EXPECT_EQ(header_value(res, "Connection"), "close");
}

TEST(DispatcherTest, Returns404WhenRouteDoesNotMatch) {
    const moji::Router router;
    const std::vector<moji::Middleware> middleware;
    const moji::Config cfg;
    const moji::Dispatcher dispatcher(router, middleware, cfg);

    moji::Request req;
    req.set_method("GET");
    req.set_target("/nope");

    const auto res = run_dispatch(dispatcher, std::move(req));
    EXPECT_EQ(res.get_status(), 404);
}

TEST(DispatcherTest, ConvertsHttpErrorsAndStdExceptions) {
    moji::Router router;
    router.add_route("GET", "/bad", moji::SyncHandler{
        [](moji::Context&) { throw moji::BadRequest("bad input"); }
    });
    router.add_route("GET", "/explicit500", moji::SyncHandler{
        [](moji::Context&) { throw moji::InternalServerError("explicit error"); }
    });
    router.add_route("GET", "/boom", moji::SyncHandler{
        [](moji::Context&) { throw std::runtime_error("unexpected failure"); }
    });

    const std::vector<moji::Middleware> middleware;
    const moji::Config cfg;
    const moji::Dispatcher dispatcher(router, middleware, cfg);

    moji::Request bad_req;
    bad_req.set_method("GET");
    bad_req.set_target("/bad");
    const auto bad_res = run_dispatch(dispatcher, std::move(bad_req));
    EXPECT_EQ(bad_res.get_status(), 400);
    const auto bad_json = moji::Json::parse(bad_res.get_body());
    ASSERT_TRUE(bad_json.has_value());
    EXPECT_EQ((*bad_json)["message"].as<std::string>(), "bad input");

    moji::Request explicit_req;
    explicit_req.set_method("GET");
    explicit_req.set_target("/explicit500");
    const auto explicit_res = run_dispatch(dispatcher, std::move(explicit_req));
    EXPECT_EQ(explicit_res.get_status(), 500);
    const auto explicit_json = moji::Json::parse(explicit_res.get_body());
    ASSERT_TRUE(explicit_json.has_value());
    EXPECT_EQ((*explicit_json)["message"].as<std::string>(), "explicit error");

    moji::Request boom_req;
    boom_req.set_method("GET");
    boom_req.set_target("/boom");
    const auto boom_res = run_dispatch(dispatcher, std::move(boom_req));
    EXPECT_EQ(boom_res.get_status(), 500);
    const auto boom_json = moji::Json::parse(boom_res.get_body());
    ASSERT_TRUE(boom_json.has_value());
    EXPECT_EQ((*boom_json)["message"].as<std::string>(), "Internal Server Error");
}

} // namespace
