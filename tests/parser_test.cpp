#include <gtest/gtest.h>

#include <cstring>
#include <vector>

#include "common/codec.hpp"
#include "common/device_id.hpp"
#include "common/message.hpp"
#include "common/parser.hpp"
#include "common/validate.hpp"

using namespace threadmetry;

namespace {

Message sample_message() {
  Message m;
  m.msg_type = kMsgTypeTelemetry;
  m.payload_len = kPayloadLenV1;
  set_device_id_from_string(m.device_id, "dev-000001");
  m.seq = 7;
  m.timestamp_unix_ms = 1'700'000'000'000ULL;
  m.temperature_milli_c = 23500;
  m.battery_pct = 88;
  m.altitude_mm = 1200;
  return m;
}

}  // namespace

TEST(ParserTest, RoundTripEndian) {
  const Message original = sample_message();
  const auto wire = encode_message(original);

  std::vector<std::uint8_t> stash;
  std::vector<ParseResult> out;
  ASSERT_FALSE(try_parse(wire, stash, out));
  ASSERT_EQ(out.size(), 1u);
  const Message& parsed = out[0].msg;
  EXPECT_EQ(parsed.seq, original.seq);
  EXPECT_EQ(parsed.temperature_milli_c, original.temperature_milli_c);
  EXPECT_EQ(parsed.battery_pct, original.battery_pct);
  EXPECT_EQ(parsed.device_id, original.device_id);
}

TEST(ParserTest, IncrementalTwoChunks) {
  const auto wire = encode_message(sample_message());
  std::vector<std::uint8_t> stash;
  std::vector<ParseResult> out;

  ASSERT_FALSE(try_parse(std::span<const std::uint8_t>(wire.data(), 20), stash, out));
  EXPECT_TRUE(out.empty());
  ASSERT_FALSE(try_parse(std::span<const std::uint8_t>(wire.data() + 20, wire.size() - 20), stash,
                         out));
  ASSERT_EQ(out.size(), 1u);
}

TEST(ParserTest, BackToBackFrames) {
  const auto w1 = encode_message(sample_message());
  auto m2 = sample_message();
  m2.seq = 8;
  const auto w2 = encode_message(m2);
  std::vector<std::uint8_t> both(w1.begin(), w1.end());
  both.insert(both.end(), w2.begin(), w2.end());

  std::vector<std::uint8_t> stash;
  std::vector<ParseResult> out;
  ASSERT_FALSE(try_parse(both, stash, out));
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[0].msg.seq, 7u);
  EXPECT_EQ(out[1].msg.seq, 8u);
}

TEST(ParserTest, BadVersionRejectedByResync) {
  auto wire = encode_message(sample_message());
  wire[0] = 99;
  std::vector<std::uint8_t> stash;
  std::vector<ParseResult> out;
  const auto err = try_parse(wire, stash, out);
  ASSERT_TRUE(err.has_value());
  // (first resync error is BadVersion for a bad version byte)
  EXPECT_EQ(*err, ParseError::BadVersion);
  EXPECT_TRUE(out.empty());
}

TEST(ParserTest, BadPayloadLength) {
  auto wire = encode_message(sample_message());
  wire[2] = 0;
  wire[3] = 10;
  std::vector<std::uint8_t> stash;
  std::vector<ParseResult> out;
  const auto err = try_parse(wire, stash, out);
  ASSERT_TRUE(err.has_value());
  EXPECT_EQ(*err, ParseError::BadPayloadLength);
  EXPECT_TRUE(out.empty());
}

TEST(ValidateTest, RejectsFutureTimestamp) {
  Message m = sample_message();
  const auto far_future = std::chrono::system_clock::now() + std::chrono::hours(24);
  m.timestamp_unix_ms = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(far_future.time_since_epoch())
          .count());
  EXPECT_EQ(validate_telemetry(m), ValidationError::TimestampInFuture);
}

TEST(ValidateTest, AcceptsCurrentTelemetry) {
  Message m = sample_message();
  const auto now = std::chrono::system_clock::now();
  m.timestamp_unix_ms = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
  EXPECT_FALSE(validate_telemetry(m, now));
}