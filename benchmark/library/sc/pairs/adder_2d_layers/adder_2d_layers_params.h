// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the adder_2d_layers pair.
// Source of truth: contracts/phase_rotation_0028.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace adder_2d_layers {

struct Params {
  static constexpr int kNbwIn = 8;
  static constexpr int kNsIn = 8;
  static constexpr int kNLevels = 3;
  static constexpr int kRegs = 0;
  static constexpr int kNbwAdderTreeOut = kNbwIn + kNLevels;
  static constexpr int kNbwEnergy = 5;
};

}  // namespace adder_2d_layers
}  // namespace cbb_sc

namespace cbb_sc {
namespace adder_2d_layers {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace adder_2d_layers
}  // namespace cbb_sc
