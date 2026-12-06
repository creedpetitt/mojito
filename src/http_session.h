#pragma once

#include <moji/config.h>

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#if MOJI_ENABLE_TLS
#include <boost/beast/ssl.hpp>
#endif

#include <memory>
#include <optional>
#include <string>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;

using tcp = boost::asio::ip::tcp;

namespace moji {

using HttpStream = beast::tcp_stream;

#if MOJI_ENABLE_TLS
using TlsStream = beast::ssl_stream<HttpStream>;
#endif

    class Dispatcher;
    class Response;

    template <class Stream>
    class HttpSession : public std::enable_shared_from_this<HttpSession<Stream>> {
        Stream stream_;
        beast::flat_buffer buffer_;
        // Reused only after the preceding response write has completed.
        std::string response_buffer_;
        std::optional<http::request_parser<http::string_body>> parser_;
        Dispatcher& dispatcher_;
        const Config& config_;
        std::string client_ip_;

    public:
        HttpSession(
            Dispatcher& dispatcher,
            const Config& config,
            Stream&& stream);

        void run();

    private:
        struct WriteOptions {
            bool keep_alive{false};
            unsigned version{11};
            bool head_only{false};
        };

        static net::awaitable<void> run_connection(
            std::shared_ptr<HttpSession> self);
        void prepare_read();
        net::awaitable<bool> read_request();
        net::awaitable<bool> handle_request();
        net::awaitable<void> write_error(
            http::status status,
            std::string_view message,
            WriteOptions opts);
        net::awaitable<void> write_string_response(Response& moji_res, WriteOptions opts);
        net::awaitable<void> write_file_response(Response& moji_res, WriteOptions opts);
        net::awaitable<void> write_response(Response& moji_res, WriteOptions opts);
        net::awaitable<void> handshake();
        net::awaitable<void> shutdown_session();
        std::string get_client_ip();
    };

} // namespace moji
