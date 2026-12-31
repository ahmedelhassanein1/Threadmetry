#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#include "common/message.hpp"
#include "server/queue_types.hpp"
#include "server/shutdown.hpp"

namespace threadmetry {

class Watchdog {
 public:
  using EnqueueAlert = std::function<void(QueueItem)>;

  Watchdog(std::int64_t silent_timeout_ms, EnqueueAlert enqueue, Shutdown& shutdown);

  void start();
  void join();

  void touch(const std::array<std::uint8_t, kDeviceIdSize>& device_id,
             std::uint64_t timestamp_unix_ms);
  void forget(const std::array<std::uint8_t, kDeviceIdSize>& device_id);

 private:
  void run();

  std::int64_t silent_timeout_ms_;
  EnqueueAlert enqueue_;
  Shutdown& shutdown_;
  std::thread thread_;
  mutable std::mutex mutex_;
  std::unordered_map<std::string, std::uint64_t> last_seen_ms_;
  std::unordered_set<std::string> silent_already_alerted_;
};

}  // namespace threadmetry