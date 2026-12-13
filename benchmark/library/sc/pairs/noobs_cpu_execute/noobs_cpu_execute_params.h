// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the noobs_cpu_execute pair.
// Source of truth: contracts/noobs_cpu.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace noobs_cpu_execute {

struct Params {
  static constexpr int kDataWidth = 8;
  static constexpr int kAddrWidth = 12;
  static constexpr int kExecNop = 0;
  static constexpr int kAluAdd = 1;
  static constexpr int kAluSub = 2;
  static constexpr int kAluAnd = 3;
  static constexpr int kAluOr = 4;
  static constexpr int kAluXor = 5;
  static constexpr int kMemRd = 6;
  static constexpr int kMemWr = 7;
  static constexpr int kOpJmp = 8;
  static constexpr int kOpCall = 9;
  static constexpr int kOpRet = 10;
};

}  // namespace noobs_cpu_execute
}  // namespace cbb_sc

namespace cbb_sc {
namespace noobs_cpu_execute {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace noobs_cpu_execute
}  // namespace cbb_sc
