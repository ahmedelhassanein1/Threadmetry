#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace threadmetry {

struct ServerConfig {
  std::uint16_t port{9000};
  std::string bind_address{"0.0.0.0"};
  std::size_t queue_capacity{10'000};
  std::size_t max_connections{256};
  std::uint16_t battery_alert_pct{15};
  std::int64_t silent_timeout_ms{5'000};
  std::size_t writer_batch_size{500};
  std::chrono::milliseconds recv_timeout{30'000};
};

ServerConfig parse_server_args(int argc, char** argv);

}  // namespace threadmetry