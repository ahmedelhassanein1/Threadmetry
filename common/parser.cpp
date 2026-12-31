#include "common/parser.hpp"

#include <cstring>

#include "common/agent_debug.hpp"

namespace threadmetry {
namespace {

std::uint16_t read_u16_be(const std::uint8_t* p) {
  return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t read_u32_be(const std::uint8_t* p) {
  return (static_cast<std::uint32_t>(p[0]) << 24) |
         (static_cast<std::uint32_t>(p[1]) << 16) |
         (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

std::uint64_t read_u64_be(const std::uint8_t* p) {
  std::uint64_t v = 0;
  for (int i = 0; i < 8; ++i) {
    v = (v << 8) | static_cast<std::uint64_t>(p[i]);
  }
  return v;
}

std::int32_t read_i32_be(const std::uint8_t* p) {
  return static_cast<std::int32_t>(read_u32_be(p));
}

std::optional<ParseError> parse_one_frame(std::span<const std::uint8_t> frame, Message& msg) {
  if (frame.size() < kFrameSize) {
    return ParseError::NeedMoreData;
  }

  msg.version = frame[0];
  if (msg.version != kProtocolVersion) {
    return ParseError::BadVersion;
  }

  msg.msg_type = frame[1];
  if (msg.msg_type != kMsgTypeTelemetry && msg.msg_type != kMsgTypeHeartbeat) {
    return ParseError::BadMessageType;
  }

  msg.payload_len = read_u16_be(frame.data() + 2);
  if (msg.payload_len != kPayloadLenV1) {
    return ParseError::BadPayloadLength;
  }

  std::memcpy(msg.device_id.data(), frame.data() + 4, kDeviceIdSize);
  msg.seq = read_u32_be(frame.data() + 20);
  msg.timestamp_unix_ms = read_u64_be(frame.data() + 24);
  msg.temperature_milli_c = read_i32_be(frame.data() + 32);
  msg.battery_pct = read_u16_be(frame.data() + 36);
  msg.altitude_mm = read_i32_be(frame.data() + 38);

  if (msg.battery_pct > 100) {
    return ParseError::BadBattery;
  }

  return std::nullopt;
}

}  // namespace

std::optional<ParseError> try_parse(std::span<const std::uint8_t> in,
                                    std::vector<std::uint8_t>& stash,
                                    std::vector<ParseResult>& out) {
  if (!in.empty()) {
    stash.insert(stash.end(), in.begin(), in.end());
  }
  // #region agent log
  if (stash.size() > 4096) {
    agent_debug::log("D", "common/parser.cpp:try_parse", "stash_unbounded_growth",
                     "\"stash_size\":" + std::to_string(stash.size()));
  }
  // #endregion agent log

  std::size_t offset = 0;
  std::optional<ParseError> first_error;
  while (stash.size() - offset >= kFrameSize) {
    Message msg;
    const auto err =
        parse_one_frame(std::span<const std::uint8_t>(stash).subspan(offset, kFrameSize), msg);
    if (err) {
      if (*err == ParseError::NeedMoreData) {
        break;
      }
      // Skip one byte and try to resync (simple strategy for corrupt stream).
      // #region agent log
      agent_debug::log("D", "common/parser.cpp:try_parse", "parser_resync_skip_byte",
                       "\"error\":\"" + std::string(to_string(*err)) +
                           "\",\"offset\":" + std::to_string(offset) +
                           ",\"stash_size\":" + std::to_string(stash.size()));
      // #endregion agent log
      if (!first_error) {
        first_error = *err;
      }
      ++offset;
      continue;
    }
    ParseResult pr;
    pr.msg = msg;
    pr.consumed = kFrameSize;
    out.push_back(pr);
    offset += kFrameSize;
  }

  if (offset > 0) {
    if (offset >= stash.size()) {
      stash.clear();
    } else {
      std::vector<std::uint8_t> remainder(stash.begin() + static_cast<std::ptrdiff_t>(offset),
                                          stash.end());
      stash.swap(remainder);
    }
  }

  return first_error;
}

}  // namespace threadmetry