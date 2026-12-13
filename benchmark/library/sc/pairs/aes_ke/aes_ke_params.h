// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization shared by both companions of the `aes_ke` pair.
// Source of truth: benchmark/library/rtl/aes_ke.sv.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>
#include <ostream>
#include <string>

#include "aes_common.h"
#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace aes_ke {

struct Params {
  static constexpr int kKeyBits = 256;
  static constexpr int kOutBits = 1920;  // 15 round keys of 128 bits
  static constexpr int kSteps = 14;
  static constexpr int kWords = 60;      // 1920 / 32
  static constexpr int kWordsPerStep = 4;
  // RTL: `o_done = key_exp_steps_ff[STEPS]`, i.e. 14 edges after the start
  // pulse. The expansion is only fully correct once the wavefront has reached
  // step 13, so this latency is also the one that matters functionally.
  static constexpr int kLatencyCycles = kSteps;
};

// The 1920-bit expanded key as 60 big-endian words, word 0 most significant.
struct ExpandedKey {
  std::array<std::uint32_t, Params::kWords> word{};

  bool operator==(const ExpandedKey& other) const { return word == other.word; }
};

inline std::ostream& operator<<(std::ostream& os, const ExpandedKey& key) {
  os << "ExpandedKey{";
  for (int i = 0; i < Params::kWords; ++i) {
    os << std::hex << (i ? " " : "") << key.word[static_cast<std::size_t>(i)];
  }
  return os << std::dec << "}";
}

inline void sc_trace(sc_core::sc_trace_file* tf, const ExpandedKey& key,
                     const std::string& name) {
  for (int i = 0; i < Params::kWords; ++i) {
    sc_core::sc_trace(tf, key.word[static_cast<std::size_t>(i)],
                      name + "[" + std::to_string(i) + "]");
  }
}

}  // namespace aes_ke
}  // namespace cbb_sc
