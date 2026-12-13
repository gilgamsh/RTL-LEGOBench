// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the poly_filter pair.
// Source of truth: contracts/poly_decimator_0001.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace poly_filter {

struct Params {
  static constexpr int kM = 4;
  static constexpr int kTaps = 8;
  static constexpr int kCoeffWidth = 16;
  static constexpr int kDataWidth = 16;
  static constexpr int kAccWidth = kDataWidth + kCoeffWidth + clog2(kTaps);
  static constexpr int kGrowth = clog2(kTaps);
  static constexpr int kPhaseWidth = clog2(kM > 1 ? kM : 2);
  static constexpr int kAddrWidth = clog2(kM * kTaps > 1 ? kM * kTaps : 2);
};

}  // namespace poly_filter
}  // namespace cbb_sc

namespace cbb_sc {
namespace poly_filter {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace poly_filter
}  // namespace cbb_sc
