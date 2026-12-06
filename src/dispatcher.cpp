#include "dispatcher.h"

#include <moji/exceptions.h>

#include <utility>

namespace moji {

namespace {
    void not_found_handler(Context& ctx) {
        ctx.response().status(404).send("404 Not Found\n");
    }
        
    const Handler& not_found() {
        static const Handler handler = not_found_handler;
        return handler;
    }
} // namespace

Dispatcher::Dispatcher(
    const Router& router,
    const std::vector<Middleware>& middleware,
    const Config& config) : router_(router), middleware_(middleware), config_(config) {}

// Loop though middleware vector and transform req/res in steps
Async<void> Dispatcher::run_middleware(
    size_t index,
    Context& ctx,
    const Handler& final_handler) const {
    if (index < middleware_.size()) {
        const auto& mw = middleware_.at(index);
        co_await mw(ctx.request(), ctx.response(),
            [this, index, &ctx, &final_handler]() -> Async<void> {
            co_await run_middleware(index + 1,ctx, final_handler);
        });
    } else {
        if (const auto* sync = std::get_if<SyncHandler>(&final_handler)) {
            (*sync)(ctx);
        } else {
            co_await std::get<AsyncHandler>(final_handler)(ctx);
        }
    }
}

Async<Response> Dispatcher::handle(
    Request req,
    const std::string_view client_ip,
    const bool keep_alive) const {

    Context ctx{std::move(req)};
    auto& request = ctx.request();
    auto& response = ctx.response();
    try {
        if (config_.expose_client_ip) {
            request.set_state("client_ip", std::string(client_ip));
        }
        std::optional<MatchedRoute> match = router_.match(request.method(), request.path());

        const Handler* handler;
        if (match.has_value()) {
            request.set_route_params(std::move(match->params));
            handler = match->handler;
        } else {
            handler = &not_found();
        }
        
        co_await run_middleware(0, ctx, *handler);
        
    } catch (const HttpError& e) {
        response.status(e.status())
           .json({
            {"error", "HTTP Error"},
            {"message", e.what()}
        });
    } catch (const std::exception& e) {
        response.status(500)
           .json({
            {"error", "Internal Server Error"},
            {"message", e.what()}
        });
    }

    response.header("Connection", keep_alive ? "keep-alive" : "close");
    response.header("Server", config_.server_name);

    co_return std::move(response);
}

} // namespace moji
