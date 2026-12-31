#include "server/memory_sink.hpp"

#include <iostream>

#include "common/device_id.hpp"

namespace threadmetry {

MemorySink::MemorySink(BoundedQueue<QueueItem>& queue, Shutdown& shutdown, std::size_t batch_size)
    : queue_(queue), shutdown_(shutdown), batch_size_(batch_size) {}

void MemorySink::start() {
  thread_ = std::thread([this] { run(); });
}

void MemorySink::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void MemorySink::flush_stats() {
  const auto now = std::chrono::steady_clock::now();
  const double sec =
      std::chrono::duration<double>(now - stats_window_start_).count();
  if (sec < 5.0) {
    return;
  }
  const double rate = window_telemetry_ / sec;
  std::cerr << "[threadmetry] telemetry/s=" << rate << " queue_depth=" << queue_.size()
            << " total_telemetry=" << telemetry_count_.load() << " total_alerts="
            << alert_count_.load() << '\n';
  stats_window_start_ = now;
  window_telemetry_ = 0;
}

void MemorySink::run() {
  using namespace std::chrono_literals;
  std::size_t since_batch = 0;
  while (!shutdown_.requested() || queue_.size() > 0) {
    QueueItem item;
    if (!queue_.pop(item, 100ms)) {
      flush_stats();
      continue;
    }
    if (item.kind == QueueItem::Kind::Telemetry) {
      telemetry_count_.fetch_add(1, std::memory_order_relaxed);
      ++window_telemetry_;
    } else {
      alert_count_.fetch_add(1, std::memory_order_relaxed);
      std::cerr << "[alert] type=" << to_string(item.alert_type)
                << " device=" << device_id_to_string(item.device_id) << " detail=" << item.detail
                << '\n';
    }
    ++since_batch;
    if (since_batch >= batch_size_) {
      since_batch = 0;
      flush_stats();
    }
  }
}

}  // namespace threadmetry