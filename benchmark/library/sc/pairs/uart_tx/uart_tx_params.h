// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the uart_tx pair.
// Source of truth: benchmark/library/rtl/uart_tx.sv (uart_0001.json is a
// module list, not a behavioural contract).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace uart_tx {

struct Params {
  static constexpr int kDataWidth = 8;
  static constexpr std::uint64_t kDataMask = mask_of(kDataWidth);
};

// RTL parity_mode: bit 0 enables parity, bit 1 selects even (1) / odd (0).
constexpr bool parity_enabled(std::uint64_t mode) { return (mode & 0x1u) != 0; }
constexpr bool parity_even(std::uint64_t mode) { return (mode & 0x2u) != 0; }

constexpr bool parity_of(std::uint64_t data) {
  bool p = false;
  for (int i = 0; i < Params::kDataWidth; ++i) {
    p ^= ((data >> i) & 1u) != 0;
  }
  return p;
}

}  // namespace uart_tx
}  // namespace cbb_sc
