#include "common/codec.hpp"

#include <cstring>

namespace threadmetry {
namespace {

void write_u16_be(std::uint8_t* p, std::uint16_t v) {
  p[0] = static_cast<std::uint8_t>((v >> 8) & 0xff);
  p[1] = static_cast<std::uint8_t>(v & 0xff);
}

void write_u32_be(std::uint8_t* p, std::uint32_t v) {
  p[0] = static_cast<std::uint8_t>((v >> 24) & 0xff);
  p[1] = static_cast<std::uint8_t>((v >> 16) & 0xff);
  p[2] = static_cast<std::uint8_t>((v >> 8) & 0xff);
  p[3] = static_cast<std::uint8_t>(v & 0xff);
}

void write_u64_be(std::uint8_t* p, std::uint64_t v) {
  for (int i = 7; i >= 0; --i) {
    p[i] = static_cast<std::uint8_t>(v & 0xff);
    v >>= 8;
  }
}

void write_i32_be(std::uint8_t* p, std::int32_t v) {
  write_u32_be(p, static_cast<std::uint32_t>(v));
}

}  // namespace

void encode_message(const Message& msg, std::uint8_t* out) {
  out[0] = msg.version;
  out[1] = msg.msg_type;
  write_u16_be(out + 2, msg.payload_len);
  std::memcpy(out + 4, msg.device_id.data(), kDeviceIdSize);
  write_u32_be(out + 20, msg.seq);
  write_u64_be(out + 24, msg.timestamp_unix_ms);
  write_i32_be(out + 32, msg.temperature_milli_c);
  write_u16_be(out + 36, msg.battery_pct);
  write_i32_be(out + 38, msg.altitude_mm);
}

std::array<std::uint8_t, kFrameSize> encode_message(const Message& msg) {
  std::array<std::uint8_t, kFrameSize> buf{};
  encode_message(msg, buf.data());
  return buf;
}

}  // namespace threadmetry