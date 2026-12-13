// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `aes_decrypt` pair.
// Source of truth: benchmark/library/rtl/aes_decrypt.sv.
#pragma once

#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace aes_decrypt {

struct Params {
  static constexpr int kKeyBits = 256;
  static constexpr int kDataBits = 128;
  static constexpr int kRounds = 14;
  // The RTL instantiates `aes_ke`, whose i_start is wired to
  // `i_start & i_update_key`. A key load therefore only happens when the two
  // are asserted together, and the 14-edge expansion wavefront must finish
  // before the round counter leaves 0.
  static constexpr int kKeyExpandCycles = kRounds;
  static constexpr int kRoundCount = 15;  // round_ff counts 0..15
};

}  // namespace aes_decrypt
}  // namespace cbb_sc
