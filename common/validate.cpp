#include "common/validate.hpp"

namespace threadmetry {

std::optional<ValidationError> validate_telemetry(const Message& msg,
                                                  std::chrono::system_clock::time_point now,
                                                  std::int64_t max_future_skew_ms) {
  if (msg.msg_type != kMsgTypeTelemetry) {
    return ValidationError::WrongMessageType;
  }
  if (msg.battery_pct > 100) {
    return ValidationError::BatteryOutOfRange;
  }
  const auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch())
                          .count();
  if (static_cast<std::int64_t>(msg.timestamp_unix_ms) >
      now_ms + max_future_skew_ms) {
    return ValidationError::TimestampInFuture;
  }
  return std::nullopt;
}

}  // namespace threadmetry