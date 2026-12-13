// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the resonator_bank pair.
// Source of truth: contracts/helmholtz_0001.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace resonator_bank {

struct Params {
  static constexpr int kWidth = 16;
  static constexpr int kFracBits = 8;
  static constexpr int kCalTolerance = 10;
};

}  // namespace resonator_bank
}  // namespace cbb_sc

namespace cbb_sc {
namespace resonator_bank {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace resonator_bank
}  // namespace cbb_sc
