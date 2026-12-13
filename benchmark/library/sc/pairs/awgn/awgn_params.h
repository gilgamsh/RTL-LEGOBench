// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the awgn pair.
// Source of truth: contracts/dynamic_equalizer_0008.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace awgn {

struct Params {
  static constexpr int kDataWidth = 16;
  static constexpr int kLutSize = 16;
};

}  // namespace awgn
}  // namespace cbb_sc

namespace cbb_sc {
namespace awgn {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace awgn
}  // namespace cbb_sc
