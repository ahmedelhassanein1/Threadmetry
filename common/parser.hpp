#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "common/errors.hpp"
#include "common/message.hpp"

namespace threadmetry {

struct ParseResult {
  Message msg;
  std::size_t consumed{0};
};

// Merges `in` into `stash` internally for this call, then parses every full frame.
// On success, complete messages are appended to `out` and `stash` retains any leftover bytes.
// Returns std::nullopt on success; otherwise the first fatal parse error (stash may be cleared
// on unrecoverable framing — v1 uses fixed size so we never need to discard mid-frame except
// on explicit errors).
std::optional<ParseError> try_parse(std::span<const std::uint8_t> in,
                                    std::vector<std::uint8_t>& stash,
                                    std::vector<ParseResult>& out);

}  // namespace threadmetry