#include <moji/middleware.h>
#include <moji/exceptions.h>

#include "url.h"

#include <boost/url/segments_encoded_view.hpp>

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <utility>

namespace moji {

namespace {

namespace fs = std::filesystem;

std::string normalize_mount(std::string mount) {
    if (mount.empty() || mount.front() != '/' ||
        mount.find_first_of("?#\\") != std::string::npos) {
        throw std::invalid_argument("Static mount must be an absolute URL path");
    }
    try {
        const auto parsed = detail::parse_request_target(mount);
        for (const auto segment : parsed.encoded_segments()) {
            const auto decoded = detail::decode_path_segment(
                {segment.data(), segment.size()});
            if (decoded == "." || decoded == ".." ||
                decoded.find_first_of("/\\") != std::string::npos ||
                decoded.find('\0') != std::string::npos) {
                throw std::invalid_argument("Invalid static mount segment");
            }
        }
    } catch (const BadRequest&) {
        throw std::invalid_argument("Invalid static mount URL path");
    }
    while (mount.size() > 1 && mount.back() == '/') {
        mount.pop_back();
    }
    return mount;
}

bool matches_mount(std::string_view path, std::string_view mount) {
    return path.starts_with(mount) &&
        (mount == "/" || path.size() == mount.size() || path[mount.size()] == '/');
}

void check_file_error(const std::error_code& ec) {
    if (!ec) return;
    if (ec == std::errc::no_such_file_or_directory || ec == std::errc::not_a_directory) {
        throw NotFound("Static file not found");
    }
    if (ec == std::errc::permission_denied || ec == std::errc::too_many_symbolic_link_levels) {
        throw Forbidden("Static file is not accessible");
    }
    throw InternalServerError("Unable to access static file");
}

fs::path canonical_file(const fs::path& root, const fs::path& candidate) {
    std::error_code ec;
    auto file = fs::canonical(candidate, ec);
    check_file_error(ec);

    // Compare filesystem components: /public-other is not beneath /public.
    const auto [fst, snd] = std::mismatch(
        root.begin(), root.end(), file.begin(), file.end());
    if (fst != root.end()) {
        throw Forbidden("Static path escapes the configured root");
    }
    for (auto part = snd; part != file.end(); ++part) {
        if (part->string().starts_with('.')) {
            throw Forbidden("Static dotfiles are not accessible");
        }
    }
    return file;
}

fs::path resolve_static_path(
    const fs::path& root, const std::string_view mount, const std::string_view path) {
    auto candidate = root;
    // Split encoded segments before decoding so %2F cannot add a directory level.
    const auto suffix = path.substr(mount == "/" ? 0 : mount.size());
    const auto parsed = detail::parse_request_target(suffix.empty() ? "/" : suffix);
    for (const auto segment : parsed.encoded_segments()) {
        auto decoded = detail::decode_path_segment({segment.data(), segment.size()});
        if (decoded.empty()) continue;
        if (decoded.front() == '.' || decoded.find_first_of("/\\") != std::string::npos ||
            decoded.find('\0') != std::string::npos) {
            throw Forbidden("Invalid static path segment");
        }
        candidate /= decoded;
    }
    return canonical_file(root, candidate);
}

std::string_view mime_type(const fs::path& file) {
    auto extension = file.extension().string();
    std::ranges::transform(extension, extension.begin(),
                           [](const unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

    static constexpr std::pair<std::string_view, std::string_view> types[] = {
        {".html", "text/html; charset=utf-8"}, {".htm", "text/html; charset=utf-8"},
        {".css", "text/css; charset=utf-8"}, {".js", "text/javascript; charset=utf-8"},
        {".mjs", "text/javascript; charset=utf-8"}, {".json", "application/json"},
        {".txt", "text/plain; charset=utf-8"}, {".svg", "image/svg+xml"},
        {".png", "image/png"}, {".jpg", "image/jpeg"}, {".jpeg", "image/jpeg"},
        {".gif", "image/gif"}, {".webp", "image/webp"}, {".avif", "image/avif"},
        {".ico", "image/vnd.microsoft.icon"}, {".pdf", "application/pdf"},
        {".wasm", "application/wasm"}, {".woff", "font/woff"}, {".woff2", "font/woff2"}
    };
    for (const auto& [suffix, type] : types) {
        if (extension == suffix) return type;
    }
    return "application/octet-stream";
}

} // namespace

Middleware static_files(std::string mount, fs::path root) {
    mount = normalize_mount(std::move(mount));
    root = fs::canonical(root);
    if (!fs::is_directory(root)) {
        throw std::invalid_argument("Static root must be a directory");
    }

    return [mount = std::move(mount), root = std::move(root)]
        (Context& ctx, Next next) -> Async<void> {
        const auto& req = ctx.request();
        auto& res = ctx.response();
        if ((req.method() != "GET" && req.method() != "HEAD") ||
            !matches_mount(req.path(), mount)) {
            co_await next();
            co_return;
        }

        auto file = resolve_static_path(root, mount, req.path());
        std::error_code ec;
        auto status = fs::status(file, ec);
        check_file_error(ec);
        if (fs::is_directory(status)) {
            if (!req.path().ends_with('/')) {
                res.redirect(std::string(req.path()) + '/', 301);
                co_return;
            }
            file = canonical_file(root, file / "index.html");
            status = fs::status(file, ec);
            check_file_error(ec);
        } else if (req.path().ends_with('/')) {
            throw NotFound("Static file not found");
        }
        if (!fs::is_regular_file(status)) {
            throw NotFound("Static file not found");
        }

        res.header("Content-Type", mime_type(file))
           .header("X-Content-Type-Options", "nosniff")
           .file(file.string());
    };
}

} // namespace moji
