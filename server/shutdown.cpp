#include "server/shutdown.hpp"

#include <csignal>

namespace threadmetry {
namespace {

Shutdown* g_shutdown = nullptr;

void on_signal(int) {
  if (g_shutdown) {
    g_shutdown->request();
  }
}

}  // namespace

void install_signal_handlers(Shutdown& shutdown) {
  g_shutdown = &shutdown;
  std::signal(SIGINT, on_signal);
  std::signal(SIGTERM, on_signal);
}

}  // namespace threadmetry