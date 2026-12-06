#pragma once

#include <moji/async.h>
#include <moji/context.h>

#include <filesystem>
#include <functional>
#include <string>

namespace moji {

struct CorsOptions {
};

using Next = std::function<Async<void>()>;
using Middleware = std::function<Async<void>(Context&, Next)>;

// Serves GET/HEAD requests beneath mount from an application-controlled directory.
// The root is resolved at registration. Dotfiles and paths escaping it are denied.
// Other methods and paths continue through next(); missing mounted files return 404.
Middleware static_files(std::string mount, std::filesystem::path root);

} // namespace moji
