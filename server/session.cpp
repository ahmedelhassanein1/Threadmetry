#include "server/session.hpp"

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <vector>

#include "common/device_id.hpp"
#include "common/parser.hpp"
#include "common/validate.hpp"

namespace threadmetry {
namespace {

struct FdCloser {
  int fd{-1};
  ~FdCloser() {
    if (fd >= 0) {
      ::close(fd);
    }
  }
};

void maybe_enqueue_low_battery(const Message& msg, std::uint16_t threshold,
                               BoundedQueue<QueueItem>& queue) {
  if (msg.battery_pct >= threshold) {
    return;
  }
  QueueItem alert;
  alert.kind = QueueItem::Kind::Alert;
  alert.alert_type = AlertType::LowBattery;
  alert.device_id = msg.device_id;
  alert.detail = "battery_pct=" + std::to_string(msg.battery_pct);
  queue.push(std::move(alert), std::chrono::seconds(30));
}

}  // namespace

void run_session(int client_fd, ServerConfig config, BoundedQueue<QueueItem>& queue,
                 Watchdog& watchdog, Shutdown& shutdown, ConnectionCount& active_connections) {
  FdCloser closer{client_fd};

  timeval tv{};
  tv.tv_sec = static_cast<time_t>(config.recv_timeout.count() / 1000);
  tv.tv_usec = static_cast<suseconds_t>((config.recv_timeout.count() % 1000) * 1000);
  ::setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

  std::vector<std::uint8_t> stash;
  std::array<std::uint8_t, kDeviceIdSize> last_device_id{};
  bool have_device{false};

  std::vector<std::uint8_t> buf(4096);
  while (!shutdown.requested()) {
    const ssize_t n = ::recv(client_fd, buf.data(), buf.size(), 0);
    if (n == 0) {
      break;
    }
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        continue;
      }
      break;
    }

    std::vector<ParseResult> parsed;
    const auto err = try_parse(std::span<const std::uint8_t>(buf.data(), static_cast<std::size_t>(n)),
                               stash, parsed);
    if (err) {
      std::cerr << "[session] parse error: " << to_string(*err) << '\n';
    }

    for (auto& pr : parsed) {
      if (const auto verr = validate_telemetry(pr.msg)) {
        std::cerr << "[session] validation: " << to_string(*verr)
                  << " device=" << device_id_to_string(pr.msg.device_id) << '\n';
        continue;
      }

      have_device = true;
      last_device_id = pr.msg.device_id;
      watchdog.touch(pr.msg.device_id, pr.msg.timestamp_unix_ms);

      QueueItem item;
      item.kind = QueueItem::Kind::Telemetry;
      item.telemetry = pr.msg;
      if (!queue.push(std::move(item), std::chrono::seconds(30))) {
        return;
      }

      maybe_enqueue_low_battery(pr.msg, config.battery_alert_pct, queue);
    }
  }

  if (have_device) {
    watchdog.forget(last_device_id);
  }
  active_connections.fetch_sub(1, std::memory_order_relaxed);
}

}  // namespace threadmetry