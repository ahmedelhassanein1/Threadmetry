#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "simulator/device.hpp"

namespace {

struct SimOptions {
  std::string host{"127.0.0.1"};
  std::uint16_t port{9000};
  int devices{10};
  double rate_hz{1.0};
  std::string device_id_prefix{"dev-"};
  int silent_device{-1};
  int low_battery_device{-1};
};

void usage(const char* prog) {
  std::cerr << "Usage: " << prog
            << " [--server HOST:PORT] [--devices N] [--rate-hz F] [--device-id-prefix P]\n"
            << "       [--silent-device INDEX] [--low-battery-device INDEX]\n";
}

SimOptions parse_args(int argc, char** argv) {
  SimOptions opt;
  for (int i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    auto need = [&](const char* name) {
      if (i + 1 >= argc) {
        throw std::runtime_error(std::string("missing value for ") + name);
      }
      return argv[++i];
    };
    if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
      usage(argv[0]);
      std::exit(0);
    } else if (std::strcmp(arg, "--server") == 0) {
      const std::string hp = need(arg);
      const auto colon = hp.find(':');
      if (colon == std::string::npos) {
        throw std::runtime_error("expected HOST:PORT");
      }
      opt.host = hp.substr(0, colon);
      opt.port = static_cast<std::uint16_t>(std::stoi(hp.substr(colon + 1)));
    } else if (std::strcmp(arg, "--devices") == 0) {
      opt.devices = std::stoi(need(arg));
    } else if (std::strcmp(arg, "--rate-hz") == 0) {
      opt.rate_hz = std::stod(need(arg));
    } else if (std::strcmp(arg, "--device-id-prefix") == 0) {
      opt.device_id_prefix = need(arg);
    } else if (std::strcmp(arg, "--silent-device") == 0) {
      opt.silent_device = std::stoi(need(arg));
    } else if (std::strcmp(arg, "--low-battery-device") == 0) {
      opt.low_battery_device = std::stoi(need(arg));
    } else {
      throw std::runtime_error(std::string("unknown arg: ") + arg);
    }
  }
  return opt;
}

std::string format_device_id(const std::string& prefix, int index) {
  std::ostringstream os;
  os << prefix << std::setw(6) << std::setfill('0') << index;
  return os.str();
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const SimOptions opt = parse_args(argc, argv);
    std::atomic<bool> stop{false};

    std::vector<std::thread> threads;
    threads.reserve(static_cast<std::size_t>(opt.devices));
    for (int i = 0; i < opt.devices; ++i) {
      threadmetry::SimDeviceConfig dev;
      dev.host = opt.host;
      dev.port = opt.port;
      dev.device_id = format_device_id(opt.device_id_prefix, i);
      dev.rate_hz = opt.rate_hz;
      dev.silent = (i == opt.silent_device);
      dev.force_low_battery = (i == opt.low_battery_device);
      threads.emplace_back(threadmetry::run_device, dev, std::ref(stop));
    }

    std::cerr << "[sim] " << opt.devices << " devices -> " << opt.host << ':' << opt.port << '\n';
    while (true) {
      std::this_thread::sleep_for(std::chrono::seconds(60));
    }
  } catch (const std::exception& ex) {
    std::cerr << "fatal: " << ex.what() << '\n';
    return 1;
  }
}