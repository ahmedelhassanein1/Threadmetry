#pragma once

#include <chrono>
#include <optional>

#include "common/errors.hpp"
#include "common/message.hpp"

namespace threadmetry {

constexpr std::int64_t kDefaultMaxFutureSkewMs = 5 * 60 * 1000;

std::optional<ValidationError> validate_telemetry(
    const Message& msg, std::chrono::system_clock::time_point now = std::chrono::system_clock::now(),
    std::int64_t max_future_skew_ms = kDefaultMaxFutureSkewMs);

}  // namespace threadmetry