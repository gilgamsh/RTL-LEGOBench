// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the cross_correlation pair.
// Source of truth: contracts/phase_rotation_0028.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace cross_correlation {

struct Params {
  static constexpr int kNsDataIn = 5;
  static constexpr int kNbwDataIn = 2;
  static constexpr int kNbiDataIn = 1;
  static constexpr int kNbwEnergy = 5;
  static constexpr int kNAdderLevels = clog2(kNsDataIn);
  static constexpr int kNbwAdderTreeIn = kNbwDataIn + 2;
  static constexpr int kNbwAdderTreeOut = kNbwAdderTreeIn + kNAdderLevels;
};

}  // namespace cross_correlation
}  // namespace cbb_sc

namespace cbb_sc {
namespace cross_correlation {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace cross_correlation
}  // namespace cbb_sc
