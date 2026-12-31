#define _GNU_SOURCE 1  // for MSG_NOSIGNAL below

#include "simulator/device.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <iostream>
#include <random>
#include <thread>
#include <vector>

#include "common/codec.hpp"
#include "common/device_id.hpp"

namespace threadmetry {
namespace {

bool send_all(int fd, const std::uint8_t* data, std::size_t len) {
  std::size_t sent = 0;
  while (sent < len) {
    // MSG_NOSIGNAL: writing to a closed socket must return EPIPE here so the
    // caller can reconnect — not kill the whole simulator with SIGPIPE.
    const ssize_t n = ::send(fd, data + sent, len - sent, MSG_NOSIGNAL);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    }
    sent += static_cast<std::size_t>(n);
  }
  return true;
}

int connect_to(const std::string& host, std::uint16_t port) {
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    return -1;
  }
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
    ::close(fd);
    return -1;
  }
  if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    ::close(fd);
    return -1;
  }
  return fd;
}

}  // namespace

void run_device(const SimDeviceConfig& config, std::atomic<bool>& stop) {
  std::mt19937 rng{std::random_device{}()};
  std::uniform_int_distribution<int> temp_jitter(-200, 200);
  std::uniform_int_distribution<int> alt_jitter(-50, 50);

  std::uint32_t seq = 0;
  const auto period =
      std::chrono::duration_cast<std::chrono::steady_clock::duration>(
          std::chrono::duration<double>(1.0 / std::max(config.rate_hz, 0.001)));

  while (!stop.load(std::memory_order_acquire)) {
    int fd = connect_to(config.host, config.port);
    if (fd < 0) {
      std::this_thread::sleep_for(std::chrono::seconds(1));
      continue;
    }

    bool sent_once = false;
    while (!stop.load(std::memory_order_acquire)) {
      const bool should_send = !config.silent || !sent_once;
      if (should_send) {
        Message msg;
        msg.msg_type = kMsgTypeTelemetry;
        msg.payload_len = kPayloadLenV1;
        set_device_id_from_string(msg.device_id, config.device_id);
        msg.seq = seq++;
        msg.timestamp_unix_ms = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch())
                .count());
        msg.temperature_milli_c = 23500 + temp_jitter(rng);
        msg.altitude_mm = 1000 + alt_jitter(rng);
        msg.battery_pct = config.force_low_battery ? 5 : 80;

        const auto wire = encode_message(msg);
        if (!send_all(fd, wire.data(), wire.size())) {
          break;
        }
        sent_once = true;
      }

      const auto start = std::chrono::steady_clock::now();
      std::this_thread::sleep_until(start + period);
    }

    ::close(fd);
  }
}

}  // namespace threadmetry