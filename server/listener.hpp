#pragma once

#include "server/bounded_queue.hpp"
#include "server/config.hpp"
#include "server/queue_types.hpp"
#include "server/shutdown.hpp"
#include "server/watchdog.hpp"

namespace threadmetry {

// Returns listen socket fd, or -1 on failure. Blocks in accept loop until shutdown.
int run_listener(const ServerConfig& config, BoundedQueue<QueueItem>& queue, Watchdog& watchdog,
                 Shutdown& shutdown);

}  // namespace threadmetry