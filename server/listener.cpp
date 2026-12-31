#include "server/listener.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <thread>
#include <chrono>

#include "server/session.hpp"

namespace threadmetry {

int run_listener(const ServerConfig& config, BoundedQueue<QueueItem>& queue, Watchdog& watchdog,
                 Shutdown& shutdown) {
  const int listen_fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    perror("socket");
    return -1;
  }

  int yes = 1;
  ::setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(config.port);
  if (::inet_pton(AF_INET, config.bind_address.c_str(), &addr.sin_addr) != 1) {
    std::cerr << "invalid bind address: " << config.bind_address << '\n';
    ::close(listen_fd);
    return -1;
  }

  if (::bind(listen_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    perror("bind");
    ::close(listen_fd);
    return -1;
  }

  if (::listen(listen_fd, SOMAXCONN) < 0) {
    perror("listen");
    ::close(listen_fd);
    return -1;
  }

  std::cerr << "[threadmetry] listening on " << config.bind_address << ':' << config.port << '\n';

  static ConnectionCount active_connections{0};

  while (!shutdown.requested()) {
    pollfd pfd{};
    pfd.fd = listen_fd;
    pfd.events = POLLIN;
    const int polled = ::poll(&pfd, 1, 500);
    if (polled < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("poll");
      break;
    }
    if (polled == 0) {
      continue;
    }

    const int client_fd = ::accept(listen_fd, nullptr, nullptr);
    if (client_fd < 0) {
      if (shutdown.requested()) {
        break;
      }
      if (errno == EINTR) {
        continue;
      }
      perror("accept");
      continue;
    }

    if (active_connections.load(std::memory_order_relaxed) >= config.max_connections) {
      std::cerr << "[listener] max connections reached, rejecting\n";
      ::close(client_fd);
      continue;
    }

    active_connections.fetch_add(1, std::memory_order_relaxed);
    std::thread(run_session, client_fd, config, std::ref(queue), std::ref(watchdog),
                std::ref(shutdown), std::ref(active_connections))
        .detach();
  }

  ::close(listen_fd);

  // Allow detached session threads to finish after shutdown (best-effort).
  while (active_connections.load(std::memory_order_relaxed) > 0) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }

  return 0;
}

}  // namespace threadmetry