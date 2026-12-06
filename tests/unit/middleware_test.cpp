#include <gtest/gtest.h>

#include <moji/context.h>
#include <moji/exceptions.h>
#include <moji/middleware.h>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>

#include <chrono>
#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {

namespace fs = std::filesystem;

class StaticFilesTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto unique = std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count());
        root_ = fs::temp_directory_path() / ("moji_static_test_" + unique);
        fs::create_directories(root_ / "docs");
        write_file(root_ / "index.html", "<h1>Home</h1>");
        write_file(root_ / "docs" / "index.html", "<h1>Docs</h1>");
        write_file(root_ / "app.json", R"({"ok":true})");
        write_file(root_ / ".secret", "hidden");
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove_all(root_, ec);
    }

    static void write_file(const fs::path& path, const std::string& content) {
        std::ofstream out(path);
        out << content;
    }

    bool run_middleware(const moji::Middleware& mw, moji::Context& ctx) {
        boost::asio::io_context io;
        std::exception_ptr error;
        bool next_called = false;

        moji::Next next = [&next_called]() -> moji::Async<void> {
            next_called = true;
            co_return;
        };

        boost::asio::co_spawn(
            io,
            mw(ctx, next),
            [&error](std::exception_ptr ep) { error = ep; });
        io.run();

        if (error) {
            std::rethrow_exception(error);
        }
        return next_called;
    }

    fs::path root_;
};

std::string header_value(const moji::Response& res, std::string_view name) {
    for (const auto& header : res.get_headers()) {
        if (header.name == name) {
            return header.value;
        }
    }
    return {};
}

TEST_F(StaticFilesTest, ValidatesMountPath) {
    EXPECT_THROW(moji::static_files("relative", root_), std::invalid_argument);
    EXPECT_THROW(moji::static_files("/assets?v=1", root_), std::invalid_argument);
    EXPECT_THROW(moji::static_files("/assets/..", root_), std::invalid_argument);
}

TEST_F(StaticFilesTest, ServesFilesWithMimeTypesAndSecurityHeader) {
    const auto mw = moji::static_files("/static", root_);

    moji::Request req;
    req.set_method("GET");
    req.set_target("/static/app.json");
    moji::Context ctx(req);

    EXPECT_FALSE(run_middleware(mw, ctx));
    EXPECT_TRUE(ctx.response().is_file());
    EXPECT_EQ(ctx.response().get_file_path(), (fs::canonical(root_) / "app.json").string());
    EXPECT_EQ(header_value(ctx.response(), "Content-Type"), "application/json");
    EXPECT_EQ(header_value(ctx.response(), "X-Content-Type-Options"), "nosniff");
}

TEST_F(StaticFilesTest, HandlesDirectoryRedirectsAndIndexFiles) {
    const auto mw = moji::static_files("/static", root_);

    moji::Request no_slash_req;
    no_slash_req.set_method("GET");
    no_slash_req.set_target("/static/docs");
    moji::Context no_slash_ctx(no_slash_req);

    EXPECT_FALSE(run_middleware(mw, no_slash_ctx));
    EXPECT_EQ(no_slash_ctx.response().get_status(), 301);
    EXPECT_EQ(header_value(no_slash_ctx.response(), "Location"), "/static/docs/");

    moji::Request slash_req;
    slash_req.set_method("HEAD");
    slash_req.set_target("/static/docs/");
    moji::Context slash_ctx(slash_req);

    EXPECT_FALSE(run_middleware(mw, slash_ctx));
    EXPECT_TRUE(slash_ctx.response().is_file());
    EXPECT_EQ(
        slash_ctx.response().get_file_path(),
        (fs::canonical(root_) / "docs" / "index.html").string());
}

TEST_F(StaticFilesTest, PassesThroughUnmatchedMethodsAndPaths) {
    const auto mw = moji::static_files("/static", root_);

    moji::Request post_req;
    post_req.set_method("POST");
    post_req.set_target("/static/app.json");
    moji::Context post_ctx(post_req);
    EXPECT_TRUE(run_middleware(mw, post_ctx));

    moji::Request prefix_req;
    prefix_req.set_method("GET");
    prefix_req.set_target("/static-other/app.json");
    moji::Context prefix_ctx(prefix_req);
    EXPECT_TRUE(run_middleware(mw, prefix_ctx));
}

TEST_F(StaticFilesTest, BlocksDotfilesAndTraversalAndReportsMissingFiles) {
    const auto mw = moji::static_files("/static", root_);

    moji::Request dot_req;
    dot_req.set_method("GET");
    dot_req.set_target("/static/.secret");
    moji::Context dot_ctx(dot_req);
    EXPECT_THROW((void)run_middleware(mw, dot_ctx), moji::Forbidden);

    moji::Request trav_req;
    trav_req.set_method("GET");
    trav_req.set_target("/static/../etc/passwd");
    moji::Context trav_ctx(trav_req);
    EXPECT_THROW((void)run_middleware(mw, trav_ctx), moji::Forbidden);

    moji::Request missing_req;
    missing_req.set_method("GET");
    missing_req.set_target("/static/does-not-exist.txt");
    moji::Context missing_ctx(missing_req);
    EXPECT_THROW((void)run_middleware(mw, missing_ctx), moji::NotFound);

    moji::Request file_slash_req;
    file_slash_req.set_method("GET");
    file_slash_req.set_target("/static/app.json/");
    moji::Context file_slash_ctx(file_slash_req);
    EXPECT_THROW((void)run_middleware(mw, file_slash_ctx), moji::NotFound);
}

} // namespace
