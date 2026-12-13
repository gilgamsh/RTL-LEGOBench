// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the top_phase_rotation pair.
// Source of truth: contracts/phase_rotation_0010.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace top_phase_rotation {

struct Params {
  static constexpr int kNsIn = 2;
  static constexpr int kNbwAng = 7;
  static constexpr int kNbwCos = 10;
  static constexpr int kNbwInData = 8;
  static constexpr int kNbwMult = kNbwInData + kNbwCos;
  static constexpr int kNbwSum = kNbwMult + 1;
  static constexpr int kNbwOutData = kNbwSum;
};

}  // namespace top_phase_rotation
}  // namespace cbb_sc

namespace cbb_sc {
namespace top_phase_rotation {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace top_phase_rotation
}  // namespace cbb_sc
