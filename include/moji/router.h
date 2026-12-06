#pragma once

#include <moji/handler.h>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace moji {

struct MatchedRoute {
    const Handler* handler;
    std::unordered_map<std::string, std::string> params;
};

class Router {
public:
    struct RouteEntry {
        std::string method;
        std::string path;
        std::vector<std::string> segments;
        Handler handler;
    };

    void add_route(std::string_view method, const std::string& path, Handler handler);

    [[nodiscard]] std::optional<MatchedRoute> match(std::string_view method, std::string_view path) const;

    [[nodiscard]] const std::vector<RouteEntry>& routes() const noexcept { return routes_; }

private:
    std::vector<RouteEntry> routes_;
};

} // namespace moji
