// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the adder_tree pair.
// Source of truth: contracts/poly_decimator_0001.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace adder_tree {

struct Params {
  static constexpr int kNumInputs = 8;
  static constexpr int kDataWidth = 32;
  static constexpr int kGrowth = clog2(kNumInputs);
  static constexpr int kOutputWidth = kDataWidth + kGrowth;
  static constexpr int kLatency = kGrowth + 1;
};

}  // namespace adder_tree
}  // namespace cbb_sc

namespace cbb_sc {
namespace adder_tree {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace adder_tree
}  // namespace cbb_sc
