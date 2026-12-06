#pragma once

#include <moji/router.h>
#include <moji/middleware.h>
#include <moji/context.h>
#include <moji/json.h>
#include <moji/config.h>

#include <atomic>
#include <concepts>
#include <functional>
#include <vector>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace moji {

class Server;
class Dispatcher;

/**
 * @brief Represents the lifecycle state of a moji application.
 */
enum class AppState {
    Configuring,
    Running, // Startup or event processing is underway; not a readiness signal.
    Stopping,
    Stopped
};

/**
 * @brief The primary entry point for a Mojito application.
 * 
 * The App class manages the internal Boost.Asio engine, application services,
 * and HTTP routing.
 * Configure routes and middleware on one thread before calling init().
 * stop() and view_state() may be called from other threads. The App must
 * outlive init() and every concurrent public call.
 */
class App {
private:
    Router router_;
    const Config config_;
    std::vector<Middleware> middleware_;
    std::unique_ptr<Dispatcher> dispatcher_;
    std::unique_ptr<Server> server_;
    std::atomic<AppState> state_{AppState::Configuring};

public:
    App();

    explicit App(Config config);

    ~App();

    /**
     * @brief Requests immediate shutdown without waiting for workers.
     * init() returns after workers finish and listener/signal cleanup completes.
     * In-flight responses are not drained. Pending operations are released
     * when the App is destroyed.
     */
    void stop() noexcept;

    /**
     * @brief Access the current lifecycle state.
     */
    [[nodiscard]] AppState view_state() const noexcept { return state_.load(); }

    /**
     * @brief Access the application configuration.
     */
    const Config& view_config() const { return config_; }

    /**
     * @brief Registers a GET route.
     *
     * The handler function takes `Context&`.
     *
     * @param path The URL path (e.g., "/users/:id").
     * @param handler The callback function or lambda.
     */
    template<typename Func>
        requires std::invocable<Func&, Context&>
    void get(const std::string& path, Func handler) {
        ensure_configuring("Cannot register GET route");
        router_.add_route("GET", path, wrap_handler(std::move(handler)));
    }

    /** @brief Registers a POST route. */
    template<typename Func>
        requires std::invocable<Func&, Context&>
    void post(const std::string& path, Func handler) {
        ensure_configuring("Cannot register POST route");
        router_.add_route("POST", path, wrap_handler(std::move(handler)));
    }

    /** @brief Registers a PUT route. */
    template<typename Func>
        requires std::invocable<Func&, Context&>
    void put(const std::string& path, Func handler) {
        ensure_configuring("Cannot register PUT route");
        router_.add_route("PUT", path, wrap_handler(std::move(handler)));
    }

    /** @brief Registers a DELETE route. */
    template<typename Func>
        requires std::invocable<Func&, Context&>
    void del(const std::string& path, Func handler) {
        ensure_configuring("Cannot register DELETE route");
        router_.add_route("DELETE", path, wrap_handler(std::move(handler)));
    }

    /** @brief Starts a background task (coroutine) in the event loop. */
    void spawn(Async<void> task) const;

    /**
     * @brief Starts the HTTP server once and blocks until shutdown completes.
     */
    void init();

    /**
     * @brief Registers global middleware.
     */
    void use(const Middleware &mw);

private:
    void ensure_configuring(const std::string& action) const {
        if (state_.load() != AppState::Configuring) {
            throw std::logic_error(action + ": app is no longer configuring.");
        }
    }

    template<typename Result>
    static void send_handler_result(Response& res, Result&& result) {
        if constexpr (std::is_convertible_v<Result, std::string>) {
            res.send(std::forward<Result>(result));
        } else {
            res.json(std::forward<Result>(result));
        }
    }

    // Adapts synchronous and asynchronous callables to the common Handler type.
    template<typename Func>
        requires std::invocable<Func&, Context&>
    Handler wrap_handler(Func handler) {
        using ReturnType = std::invoke_result_t<Func&, Context&>;
        using AsyncInfo = async_result<ReturnType>;

        if constexpr (AsyncInfo::is_async) {
            return AsyncHandler{
                [handler = std::move(handler)](Context& ctx) mutable -> Async<void> {
                    if constexpr (std::is_void_v<typename AsyncInfo::type>) {
                        co_await std::invoke(handler, ctx);
                    } else {
                        send_handler_result(ctx.response(), co_await std::invoke(handler, ctx));
                    }
                }
            };
        } else {
            return SyncHandler{
                [handler = std::move(handler)](Context& ctx) mutable -> void {
                    if constexpr (std::is_void_v<ReturnType>) {
                        std::invoke(handler, ctx);
                    } else {
                        send_handler_result(ctx.response(), std::invoke(handler, ctx));
                    }
                }
            };
        }
    }
};
} // namespace moji
