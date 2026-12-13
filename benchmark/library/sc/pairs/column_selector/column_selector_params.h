// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `column_selector` pair.
// Source of truth: benchmark/library/contracts/event_storing_0001.json and
// benchmark/library/rtl/column_selector.sv.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace column_selector {

struct Params {
  static constexpr int kWordBits = 8;   // NBW_STR
  static constexpr int kSelectBits = 2; // NBW_COL
  static constexpr int kColumns = 4;    // NS_COLS
  static constexpr int kDataBits = kWordBits * kColumns;
  static constexpr std::uint64_t kWordMask = mask_of(kWordBits);
  static constexpr std::uint64_t kDataMask = mask_of(kDataBits);
};

}  // namespace column_selector
}  // namespace cbb_sc
