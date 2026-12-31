#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "common/message.hpp"

namespace threadmetry {

std::array<std::uint8_t, kFrameSize> encode_message(const Message& msg);
void encode_message(const Message& msg, std::uint8_t* out);

}  // namespace threadmetry