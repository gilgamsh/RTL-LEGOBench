// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `aes_dec_top` pair.
// Source of truth: benchmark/library/rtl/aes_dec_top.sv.
#pragma once

#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace aes_dec_top {

// Mode constants live in the shared header so both AES tops agree on them.
using aes::kAesCbc;
using aes::kAesCfb;
using aes::kAesCtr;
using aes::kAesEcb;
using aes::kAesOfb;
using aes::kAesPcbc;
using aes::aes_mode_name;

struct Params {
  static constexpr int kKeyBits = 256;
  static constexpr int kDataBits = 128;
  static constexpr int kModeBits = 3;
  static constexpr int kCounterBits = 32;
  // ECB/CBC/PCBC go through the decrypt core, which waits 14 edges for its
  // key-expansion wavefront and then runs 15 rounds.
  static constexpr int kKeyExpandCycles = 14;
};

}  // namespace aes_dec_top
}  // namespace cbb_sc
