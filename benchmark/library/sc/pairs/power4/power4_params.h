// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the power4 pair.
// Source of truth: contracts/phase_rotation_0010.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace power4 {

struct Params {
  static constexpr int kNbwIn = 8;
  static constexpr int kNbwOut = kNbwIn * 4;
  static constexpr int kNbwSquare = 2 * kNbwIn;
  static constexpr int kNbwFourth = 2 * kNbwSquare;
};

}  // namespace power4
}  // namespace cbb_sc

namespace cbb_sc {
namespace power4 {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace power4
}  // namespace cbb_sc
