// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `inv_sbox` pair.
// Source of truth: benchmark/library/rtl/inv_sbox.sv (the AES inverse S-box).
#pragma once

#include <cstdint>

#include "aes_tables.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace inv_sbox {

struct Params {
  static constexpr int kWidth = 8;
  static constexpr int kEntries = 256;
};

}  // namespace inv_sbox
}  // namespace cbb_sc
