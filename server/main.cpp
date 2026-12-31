#include <iostream>
#include <stdexcept>

#include "server/bounded_queue.hpp"
#include "server/config.hpp"
#include "server/listener.hpp"
#include "server/memory_sink.hpp"
#include "server/queue_types.hpp"
#include "server/shutdown.hpp"
#include "server/watchdog.hpp"

int main(int argc, char** argv) {
  try {
    const auto config = threadmetry::parse_server_args(argc, argv);

    threadmetry::Shutdown shutdown;
    threadmetry::install_signal_handlers(shutdown);

    threadmetry::BoundedQueue<threadmetry::QueueItem> queue(config.queue_capacity);

    threadmetry::MemorySink sink(queue, shutdown, config.writer_batch_size);
    sink.start();

    threadmetry::Watchdog watchdog(
        config.silent_timeout_ms,
        [&](threadmetry::QueueItem alert) {
          queue.push(std::move(alert), std::chrono::seconds(5));
        },
        shutdown);
    watchdog.start();

    const int rc = threadmetry::run_listener(config, queue, watchdog, shutdown);

    shutdown.request();
    queue.close();
    sink.join();
    watchdog.join();

    return rc < 0 ? 1 : 0;
  } catch (const std::exception& ex) {
    std::cerr << "fatal: " << ex.what() << '\n';
    return 1;
  }
}