#pragma once

#include <moji/request.h>
#include <moji/response.h>

namespace moji {
    class Context {
    public:
        Context() = default;
        explicit Context(Request req) : request_(std::move(req)) {}

        Request& request() noexcept { return request_; }
        const Request& request() const noexcept { return request_; }
        Response& response() noexcept { return response_; }
        const Response& response() const noexcept { return response_; }

    private:
        Request request_;
        Response response_;
    };
}
