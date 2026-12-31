#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <string>

#include "common/message.hpp"

namespace threadmetry {

struct SimDeviceConfig {
  std::string host;
  std::uint16_t port{9000};
  std::string device_id;
  double rate_hz{1.0};
  bool silent{false};
  bool force_low_battery{false};
};

void run_device(const SimDeviceConfig& config, std::atomic<bool>& stop);

}  // namespace threadmetry