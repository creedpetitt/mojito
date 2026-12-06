#pragma once

#include <moji/header.h>
#include <moji/json.h>

#include <concepts>
#include <optional>
#include <string>
#include <string_view>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <vector>

namespace moji {

class Response {

public:
    // Status and headers
    Response& status(int code);
    Response& header(std::string_view key, std::string_view value);
    Response& set_header(std::string_view key, std::string_view value);
    Response& add_header(std::string_view key, std::string_view value);
    Response& headers(std::initializer_list<std::pair<std::string, std::string>> headers);

    // Payload / Body
    Response& send(std::string text);
    Response& file(std::string path);
    Response& json(const Json& data);
    template<typename T>
        requires std::constructible_from<Json, T> &&
                 (!std::same_as<std::remove_cvref_t<T>, Json>)
    Response& json(T&& data) {
        return json(Json(std::forward<T>(data)));
    }
    Response& json_raw(std::string_view body);


    // Getters / Inspection
    [[nodiscard]] int get_status() const;
    [[nodiscard]] const std::string& get_body() const;
    [[nodiscard]] const std::vector<Header>& get_headers() const;
    [[nodiscard]] bool is_file() const;
    [[nodiscard]] const std::string& get_file_path() const;
    [[nodiscard]] std::string build_response() const;
    std::string take_body();

    // Helper methods for common response patterns
    Response& redirect(const std::string& url, int code = 302);
    Response& no_content();
    Response& created(const std::string& location = "");
    Response& accepted();
    Response& error(int code, std::string_view message);
    Response& bad_request(const std::string& message);
    Response& unauthorized(const std::string& message = "Unauthorized");
    Response& forbidden(const std::string& message = "Forbidden");
    Response& not_found(const std::string& message = "Not Found");


private:
    int status_code_{200};
    std::vector<Header> headers_;
    std::string body_;
    std::optional<std::string> file_path_;
};

} // namespace moji
