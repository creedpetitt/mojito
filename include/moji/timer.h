#pragma once

#include <moji/async.h>
#include <chrono>

namespace moji {

Async<void> delay(std::chrono::steady_clock::duration duration);

}