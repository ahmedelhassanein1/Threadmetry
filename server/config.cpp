#include "server/config.hpp"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace threadmetry {

namespace {

void usage(const char* prog) {
  std::cerr
      << "Usage: " << prog
      << " [--port N] [--bind ADDR] [--queue-capacity N] [--max-connections N]\n"
      << "       [--battery-alert-pct N] [--silent-timeout-ms N]\n";
}

}  // namespace

ServerConfig parse_server_args(int argc, char** argv) {
  ServerConfig cfg;
  for (int i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    auto need_value = [&](const char* name) -> const char* {
      if (i + 1 >= argc) {
        throw std::runtime_error(std::string("missing value for ") + name);
      }
      return argv[++i];
    };
    if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
      usage(argv[0]);
      std::exit(0);
    } else if (std::strcmp(arg, "--port") == 0) {
      cfg.port = static_cast<std::uint16_t>(std::stoi(need_value(arg)));
    } else if (std::strcmp(arg, "--bind") == 0) {
      cfg.bind_address = need_value(arg);
    } else if (std::strcmp(arg, "--queue-capacity") == 0) {
      cfg.queue_capacity = static_cast<std::size_t>(std::stoull(need_value(arg)));
    } else if (std::strcmp(arg, "--max-connections") == 0) {
      cfg.max_connections = static_cast<std::size_t>(std::stoull(need_value(arg)));
    } else if (std::strcmp(arg, "--battery-alert-pct") == 0) {
      cfg.battery_alert_pct = static_cast<std::uint16_t>(std::stoi(need_value(arg)));
    } else if (std::strcmp(arg, "--silent-timeout-ms") == 0) {
      cfg.silent_timeout_ms = std::stoll(need_value(arg));
    } else {
      throw std::runtime_error(std::string("unknown argument: ") + arg);
    }
  }
  return cfg;
}

}  // namespace threadmetry