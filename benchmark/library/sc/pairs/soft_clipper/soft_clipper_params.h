// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the soft_clipper pair.
// Source of truth: the frozen RTL defaults.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace soft_clipper {

struct Params {
  static constexpr int kWidth = 16;
};

}  // namespace soft_clipper
}  // namespace cbb_sc

namespace cbb_sc {
namespace soft_clipper {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace soft_clipper
}  // namespace cbb_sc
