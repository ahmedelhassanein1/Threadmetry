#pragma once

#include <array>
#include <cstdint>

namespace threadmetry {

constexpr std::size_t kDeviceIdSize = 16;
constexpr std::size_t kFrameSize = 42;
constexpr std::size_t kPayloadLenV1 = 38;
constexpr std::uint8_t kProtocolVersion = 1;
constexpr std::uint8_t kMsgTypeTelemetry = 0x01;
constexpr std::uint8_t kMsgTypeHeartbeat = 0x02;

struct Message {
  std::uint8_t version{kProtocolVersion};
  std::uint8_t msg_type{kMsgTypeTelemetry};
  std::uint16_t payload_len{kPayloadLenV1};
  std::array<std::uint8_t, kDeviceIdSize> device_id{};
  std::uint32_t seq{0};
  std::uint64_t timestamp_unix_ms{0};
  std::int32_t temperature_milli_c{0};
  std::uint16_t battery_pct{0};
  std::int32_t altitude_mm{0};
};

}  // namespace threadmetry