// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `noobs_cpu_ifetch` pair.
// Source of truth: benchmark/library/rtl/noobs_cpu_ifetch.v (module `ifetch`).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace noobs_cpu_ifetch {

struct Params {
  static constexpr int kAddrBits = 12;
  static constexpr int kInstBits = 8;
  static constexpr std::uint64_t kAddrMask = mask_of(kAddrBits);
  static constexpr std::uint64_t kInstMask = mask_of(kInstBits);
};

}  // namespace noobs_cpu_ifetch
}  // namespace cbb_sc
