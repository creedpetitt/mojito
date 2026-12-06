#pragma once

#include <moji/async.h>
#include <moji/context.h>

#include <variant>
#include <functional>

namespace moji {

using AsyncHandler = std::function<Async<void>(Context&)>;
using SyncHandler = std::function<void(Context&)>;
using Handler = std::variant<AsyncHandler, SyncHandler>;

} // namespace moji
