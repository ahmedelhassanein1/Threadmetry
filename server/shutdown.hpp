#pragma once

#include <atomic>

namespace threadmetry {

class Shutdown {
 public:
  bool requested() const { return flag_.load(std::memory_order_acquire); }

  void request() { flag_.store(true, std::memory_order_release); }

 private:
  std::atomic<bool> flag_{false};
};

void install_signal_handlers(Shutdown& shutdown);

}  // namespace threadmetry