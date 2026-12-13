// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the edma_regs pair.
// Source of truth: contracts/edma_0008.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace edma_regs {

struct Params {
  static constexpr int kAw = 32;
  static constexpr int kPw = 3 * kAw + 8;
  static constexpr int kPwHigh = kPw - 64;
};

}  // namespace edma_regs
}  // namespace cbb_sc

namespace cbb_sc {
namespace edma_regs {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace edma_regs
}  // namespace cbb_sc
