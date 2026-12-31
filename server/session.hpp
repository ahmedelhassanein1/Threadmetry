#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <thread>

#include "server/bounded_queue.hpp"
#include "server/config.hpp"
#include "server/queue_types.hpp"
#include "server/shutdown.hpp"
#include "server/watchdog.hpp"

namespace threadmetry {

using ConnectionCount = std::atomic<std::size_t>;

void run_session(int client_fd, ServerConfig config, BoundedQueue<QueueItem>& queue,
                 Watchdog& watchdog, Shutdown& shutdown, ConnectionCount& active_connections);

}  // namespace threadmetry