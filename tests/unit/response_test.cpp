#include <gtest/gtest.h>

#include <moji/response.h>

#include <stdexcept>
#include <string>

namespace {

TEST(ResponseTest, DefaultsAndBodySelection) {
    moji::Response res;
    EXPECT_EQ(res.get_status(), 200);
    EXPECT_FALSE(res.is_file());
    EXPECT_TRUE(res.get_body().empty());
    EXPECT_THROW((void)res.get_file_path(), std::logic_error);

    res.status(201).send("hello");
    EXPECT_EQ(res.get_status(), 201);
    EXPECT_EQ(res.get_body(), "hello");
    EXPECT_FALSE(res.is_file());

    res.file("assets/manual.pdf");
    EXPECT_TRUE(res.is_file());
    EXPECT_EQ(res.get_file_path(), "assets/manual.pdf");
    EXPECT_TRUE(res.get_body().empty());

    res.send("replaced");
    EXPECT_FALSE(res.is_file());
    EXPECT_EQ(res.get_body(), "replaced");
    EXPECT_EQ(res.take_body(), "replaced");
    EXPECT_TRUE(res.get_body().empty());
}

TEST(ResponseTest, ManagesHeaders) {
    moji::Response res;
    res.header("X-One", "1")
       .set_header("x-one", "updated")
       .add_header("Set-Cookie", "a=1")
       .add_header("Set-Cookie", "b=2")
       .headers({{"X-Two", "2"}, {"x-two", "2b"}});

    const auto& headers = res.get_headers();
    ASSERT_EQ(headers.size(), 4u);
    EXPECT_EQ(headers[0].name, "x-one");
    EXPECT_EQ(headers[0].value, "updated");
    EXPECT_EQ(headers[1].name, "Set-Cookie");
    EXPECT_EQ(headers[1].value, "a=1");
    EXPECT_EQ(headers[2].name, "Set-Cookie");
    EXPECT_EQ(headers[2].value, "b=2");
    EXPECT_EQ(headers[3].name, "x-two");
    EXPECT_EQ(headers[3].value, "2b");
}

TEST(ResponseTest, JsonAndHelperResponses) {
    moji::Response json_res;
    json_res.json(moji::Json{{"ok", true}});
    EXPECT_EQ(json_res.get_status(), 200);
    EXPECT_FALSE(json_res.is_file());
    ASSERT_EQ(json_res.get_headers().size(), 1u);
    EXPECT_EQ(json_res.get_headers()[0].name, "Content-Type");
    EXPECT_EQ(json_res.get_headers()[0].value, "application/json");

    const auto parsed = moji::Json::parse(json_res.get_body());
    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE((*parsed)["ok"].as<bool>());

    moji::Response raw_res;
    raw_res.json_raw(R"({"raw":1})");
    EXPECT_EQ(raw_res.get_body(), R"({"raw":1})");

    moji::Response redirect_res;
    redirect_res.redirect("/login", 301);
    EXPECT_EQ(redirect_res.get_status(), 301);
    EXPECT_EQ(redirect_res.get_headers()[0].name, "Location");
    EXPECT_EQ(redirect_res.get_headers()[0].value, "/login");

    moji::Response created_res;
    created_res.created("/users/7");
    EXPECT_EQ(created_res.get_status(), 201);
    EXPECT_EQ(created_res.get_headers()[0].value, "/users/7");

    moji::Response no_content_res;
    no_content_res.send("temp").no_content();
    EXPECT_EQ(no_content_res.get_status(), 204);
    EXPECT_TRUE(no_content_res.get_body().empty());

    moji::Response accepted_res;
    accepted_res.accepted();
    EXPECT_EQ(accepted_res.get_status(), 202);
}

TEST(ResponseTest, ErrorHelpersAndBuildResponse) {
    moji::Response err;
    err.bad_request("invalid id");
    EXPECT_EQ(err.get_status(), 400);
    const auto err_json = moji::Json::parse(err.get_body());
    ASSERT_TRUE(err_json.has_value());
    EXPECT_EQ((*err_json)["error"].as<std::string>(), "Bad Request");
    EXPECT_EQ((*err_json)["message"].as<std::string>(), "invalid id");

    EXPECT_EQ(moji::Response{}.unauthorized().get_status(), 401);
    EXPECT_EQ(moji::Response{}.forbidden().get_status(), 403);
    EXPECT_EQ(moji::Response{}.not_found().get_status(), 404);

    moji::Response wire;
    wire.status(200).header("Content-Type", "text/plain").send("hi");
    EXPECT_EQ(
        wire.build_response(),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 2\r\n"
        "\r\n"
        "hi");
}

} // namespace
