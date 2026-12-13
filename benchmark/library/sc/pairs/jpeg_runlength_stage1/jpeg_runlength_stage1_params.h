// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the
// jpeg_runlength_stage1 pair. Source of truth:
// benchmark/library/contracts/jpeg_runlength_enc_0001.json (synchronous
// active-high reset, coefficient_width 12, 64 block coefficients).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace jpeg_runlength_stage1 {

struct Params {
  static constexpr int kCoeffWidth = 12;
  static constexpr int kSymbolWidth = 4;
  static constexpr int kBlockPosWidth = 6;
  static constexpr std::uint64_t kCoeffMask = mask_of(kCoeffWidth);
  static constexpr std::uint64_t kSymbolMask = mask_of(kSymbolWidth);
  static constexpr std::uint64_t kBlockPosMask = mask_of(kBlockPosWidth);
  static constexpr std::uint64_t kLastBlockPos = 63;
  static constexpr std::uint64_t kEobBlockPos = 62;
  static constexpr std::uint64_t kZrlZeroRun = 15;

  // RTL coefficient_size(): bit length of the sign-extended magnitude,
  // truncated to SYMBOL_WIDTH bits.
  static int coefficient_size(std::uint64_t raw) {
    const std::uint64_t v = raw & kCoeffMask;
    const std::int64_t signed_value =
        (v & (std::uint64_t{1} << (kCoeffWidth - 1)))
            ? static_cast<std::int64_t>(v) - (static_cast<std::int64_t>(1) << kCoeffWidth)
            : static_cast<std::int64_t>(v);
    std::uint64_t magnitude = signed_value < 0
                                  ? static_cast<std::uint64_t>(-signed_value)
                                  : static_cast<std::uint64_t>(signed_value);
    int bits = 0;
    while (magnitude != 0) {
      ++bits;
      magnitude >>= 1;
    }
    return bits & static_cast<int>(kSymbolMask);
  }
};

}  // namespace jpeg_runlength_stage1
}  // namespace cbb_sc
