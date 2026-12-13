// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the baud_gen pair.
// Source of truth: benchmark/library/rtl/baud_gen.sv (uart_0001 lists it).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace baud_gen {

struct Params {
  static constexpr int kBaudWidth = 16;
  static constexpr int kTxCountWidth = 19;
  static constexpr int kRxCountWidth = 16;
  static constexpr std::uint64_t kBaudMask = mask_of(kBaudWidth);
  static constexpr std::uint64_t kTxCountMask = mask_of(kTxCountWidth);
  static constexpr std::uint64_t kRxCountMask = mask_of(kRxCountWidth);
};

}  // namespace baud_gen
}  // namespace cbb_sc
