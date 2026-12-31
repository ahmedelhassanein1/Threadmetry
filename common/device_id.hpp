#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <string>

#include "common/message.hpp"

namespace threadmetry {

inline void set_device_id_from_string(std::array<std::uint8_t, kDeviceIdSize>& out,
                                      std::string_view text) {
  out.fill(0);
  const std::size_t n = std::min(text.size(), kDeviceIdSize);
  std::memcpy(out.data(), text.data(), n);
}

inline std::string device_id_to_string(const std::array<std::uint8_t, kDeviceIdSize>& id) {
  std::size_t len = kDeviceIdSize;
  while (len > 0 && id[len - 1] == 0) {
    --len;
  }
  return std::string(reinterpret_cast<const char*>(id.data()), len);
}

inline std::string device_id_to_hex(const std::array<std::uint8_t, kDeviceIdSize>& id) {
  std::ostringstream os;
  os << std::hex;
  for (std::uint8_t b : id) {
    if (b < 16) {
      os << '0';
    }
    os << static_cast<unsigned>(b);
  }
  return os.str();
}

}  // namespace threadmetry