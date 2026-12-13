// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `aes_enc_top` pair.
// Source of truth: benchmark/library/rtl/aes_enc_top.sv.
#pragma once

#include <cstdint>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace aes_enc_top {

// Mode constants live in the shared header so both AES tops agree on them.
using aes::aes_mode_name;
using aes::kAesCbc;
using aes::kAesCfb;
using aes::kAesCtr;
using aes::kAesEcb;
using aes::kAesOfb;
using aes::kAesPcbc;

struct Params {
  static constexpr int kKeyBits = 256;
  static constexpr int kDataBits = 128;
  static constexpr int kModeBits = 3;
  static constexpr int kCounterBits = 32;
  // The wrapper handshake costs one extra edge around the inner cipher's
  // 15-cycle latency, plus the 14-cycle key-expansion wavefront on a key load.
  static constexpr int kCipherLatency = 14;
  static constexpr int kKeyExpandCycles = 14;
};

}  // namespace aes_enc_top
}  // namespace cbb_sc
