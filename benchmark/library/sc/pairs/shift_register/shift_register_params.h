// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the shift_register
// pair. Source of truth: benchmark/library/rtl/shift_register.sv.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace shift_register {

struct Params {
  static constexpr int kTaps = 8;
  static constexpr int kDataWidth = 8;
  static constexpr int kPackedBits = kTaps * kDataWidth;
  static constexpr std::uint64_t kDataMask = mask_of(kDataWidth);
};

}  // namespace shift_register
}  // namespace cbb_sc
