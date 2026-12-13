// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the modulator pair.
// Source of truth: benchmark/library/rtl/modulator.sv
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace modulator {

struct Params {
  static constexpr int kWidth = 16;
  static constexpr std::uint64_t kMask = mask_of(kWidth);
  static constexpr std::uint64_t kMax = kMask;
};

}  // namespace modulator
}  // namespace cbb_sc
