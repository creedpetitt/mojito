#include <boost/asio/use_awaitable.hpp>
#include <moji/timer.h>

#include <boost/asio.hpp>

#include <chrono>

namespace net = boost::asio;

namespace moji {

Async<void> delay(std::chrono::steady_clock::duration duration) {
    auto executor = co_await boost::asio::this_coro::executor;
    net::steady_timer timer{executor};
    timer.expires_after(duration);
    co_await timer.async_wait(net::use_awaitable);
}

} // namespace moji 