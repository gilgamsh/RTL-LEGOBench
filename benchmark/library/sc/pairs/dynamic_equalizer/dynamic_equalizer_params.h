// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the dynamic_equalizer pair.
// Source of truth: contracts/dynamic_equalizer_0008.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace dynamic_equalizer {

struct Params {
  static constexpr int kTapNum = 7;
  static constexpr int kDataWidth = 16;
  static constexpr int kCoeffWidth = 16;
  static constexpr int kMu = 15;
  static constexpr int kAccWidth = kDataWidth + kCoeffWidth + 1;
  static constexpr int kAuxWidth = kDataWidth + kCoeffWidth + 1;
  static constexpr int kErrorWidth = kDataWidth + (2 * kDataWidth + 1);
  static constexpr int kCenterTap = (kTapNum - 1) / 2;
};

}  // namespace dynamic_equalizer
}  // namespace cbb_sc

namespace cbb_sc {
namespace dynamic_equalizer {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace dynamic_equalizer
}  // namespace cbb_sc
