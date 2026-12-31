#pragma once

#include <string>

namespace threadmetry {

enum class ParseError {
  NeedMoreData,
  BadVersion,
  BadMessageType,
  BadPayloadLength,
  BadBattery,
  FrameTooLarge,
};

inline const char* to_string(ParseError e) {
  switch (e) {
    case ParseError::NeedMoreData:
      return "need_more_data";
    case ParseError::BadVersion:
      return "bad_version";
    case ParseError::BadMessageType:
      return "bad_message_type";
    case ParseError::BadPayloadLength:
      return "bad_payload_length";
    case ParseError::BadBattery:
      return "bad_battery";
    case ParseError::FrameTooLarge:
      return "frame_too_large";
  }
  return "unknown";
}

enum class ValidationError {
  WrongMessageType,
  BatteryOutOfRange,
  TimestampInFuture,
};

inline const char* to_string(ValidationError e) {
  switch (e) {
    case ValidationError::WrongMessageType:
      return "wrong_message_type";
    case ValidationError::BatteryOutOfRange:
      return "battery_out_of_range";
    case ValidationError::TimestampInFuture:
      return "timestamp_in_future";
  }
  return "unknown";
}

}  // namespace threadmetry