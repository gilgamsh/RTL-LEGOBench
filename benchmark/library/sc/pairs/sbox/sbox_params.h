// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `sbox` pair.
// Source of truth: benchmark/library/rtl/sbox.sv (the AES forward S-box).
#pragma once

#include <cstdint>

#include "aes_tables.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace sbox {

struct Params {
  static constexpr int kWidth = 8;
  static constexpr int kEntries = 256;
};

}  // namespace sbox
}  // namespace cbb_sc
