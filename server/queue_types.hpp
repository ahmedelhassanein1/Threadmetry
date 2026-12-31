#pragma once

#include <array>
#include <string>

#include "common/message.hpp"

namespace threadmetry {

enum class AlertType {
  LowBattery,
  SilentDevice,
  InvalidMessage,
};

inline const char* to_string(AlertType t) {
  switch (t) {
    case AlertType::LowBattery:
      return "low_battery";
    case AlertType::SilentDevice:
      return "silent_device";
    case AlertType::InvalidMessage:
      return "invalid_message";
  }
  return "unknown";
}

struct QueueItem {
  enum class Kind { Telemetry, Alert };
  Kind kind{Kind::Telemetry};
  Message telemetry{};
  AlertType alert_type{AlertType::InvalidMessage};
  std::array<std::uint8_t, kDeviceIdSize> device_id{};
  std::string detail;
};

}  // namespace threadmetry