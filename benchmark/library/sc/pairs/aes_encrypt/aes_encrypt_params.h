// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `aes_encrypt` pair.
// Source of truth: benchmark/library/rtl/aes_encrypt.sv.
#pragma once

#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace aes_encrypt {

struct Params {
  static constexpr int kKeyBits = 256;
  static constexpr int kDataBits = 128;
  static constexpr int kRounds = 14;
  // The RTL accepts a block on the `i_start` edge and raises o_done on the 15th
  // edge after it (when round_ff reaches 14). Because the harness records an
  // output at the negedge *following* the edge that produced it, the done
  // appears 14 cycle slots after the start slot.
  static constexpr int kDoneAfterCycles = kRounds;
  // Key expansion needs the same 14-edge wavefront before it is usable.
  static constexpr int kKeyExpandCycles = kRounds;
};

}  // namespace aes_encrypt
}  // namespace cbb_sc
