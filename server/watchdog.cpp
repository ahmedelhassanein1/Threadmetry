#include "server/watchdog.hpp"

#include <cstring>
#include <thread>
#include <vector>

#include "common/device_id.hpp"

namespace threadmetry {

Watchdog::Watchdog(std::int64_t silent_timeout_ms, EnqueueAlert enqueue, Shutdown& shutdown)
    : silent_timeout_ms_(silent_timeout_ms),
      enqueue_(std::move(enqueue)),
      shutdown_(shutdown) {}

void Watchdog::start() {
  thread_ = std::thread([this] { run(); });
}

void Watchdog::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void Watchdog::touch(const std::array<std::uint8_t, kDeviceIdSize>& device_id,
                     std::uint64_t timestamp_unix_ms) {
  const std::string key = device_id_to_string(device_id);
  std::lock_guard lock(mutex_);
  last_seen_ms_[key] = timestamp_unix_ms;
  silent_already_alerted_.erase(key);
}

void Watchdog::forget(const std::array<std::uint8_t, kDeviceIdSize>& device_id) {
  const std::string key = device_id_to_string(device_id);
  std::lock_guard lock(mutex_);
  last_seen_ms_.erase(key);
  silent_already_alerted_.erase(key);
}

void Watchdog::run() {
  using namespace std::chrono_literals;
  while (!shutdown_.requested()) {
    std::this_thread::sleep_for(1s);
    const auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

    std::vector<std::pair<std::array<std::uint8_t, kDeviceIdSize>, std::string>> silent_devices;
    {
      std::lock_guard lock(mutex_);
      for (const auto& [key, last_ms] : last_seen_ms_) {
        if (silent_already_alerted_.contains(key)) {
          continue;
        }
        if (now_ms - static_cast<std::int64_t>(last_ms) > silent_timeout_ms_) {
          silent_already_alerted_.insert(key);
          std::array<std::uint8_t, kDeviceIdSize> id{};
          const std::size_t n = std::min(key.size(), id.size());
          std::memcpy(id.data(), key.data(), n);
          silent_devices.emplace_back(id, key);
        }
      }
    }

    for (auto& [id, key] : silent_devices) {
      QueueItem item;
      item.kind = QueueItem::Kind::Alert;
      item.alert_type = AlertType::SilentDevice;
      item.device_id = id;
      item.detail = "no telemetry for " + std::to_string(silent_timeout_ms_) + "ms";
      enqueue_(std::move(item));
    }
  }
}

}  // namespace threadmetry