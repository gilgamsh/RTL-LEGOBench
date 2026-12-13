// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the noobs_cpu_reg_file pair.
// Source of truth: contracts/noobs_cpu.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace noobs_cpu_reg_file {

struct Params {
  static constexpr int kRegWidth = 8;
};

}  // namespace noobs_cpu_reg_file
}  // namespace cbb_sc

namespace cbb_sc {
namespace noobs_cpu_reg_file {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace noobs_cpu_reg_file
}  // namespace cbb_sc
