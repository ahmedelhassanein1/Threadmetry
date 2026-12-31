#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>

#include "server/bounded_queue.hpp"
#include "server/queue_types.hpp"
#include "server/shutdown.hpp"

namespace threadmetry {

class MemorySink {
 public:
  MemorySink(BoundedQueue<QueueItem>& queue, Shutdown& shutdown, std::size_t batch_size);

  void start();
  void join();

  std::uint64_t telemetry_count() const {
    return telemetry_count_.load(std::memory_order_relaxed);
  }
  std::uint64_t alert_count() const { return alert_count_.load(std::memory_order_relaxed); }

 private:
  void run();
  void flush_stats();

  BoundedQueue<QueueItem>& queue_;
  Shutdown& shutdown_;
  std::size_t batch_size_;
  std::thread thread_;
  std::atomic<std::uint64_t> telemetry_count_{0};
  std::atomic<std::uint64_t> alert_count_{0};
  std::chrono::steady_clock::time_point stats_window_start_{std::chrono::steady_clock::now()};
  std::uint64_t window_telemetry_{0};
};

}  // namespace threadmetry