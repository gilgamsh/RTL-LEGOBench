// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// usb2p0_core_dual_core_0035 pair.
//
// Source of truth: benchmark/library/rtl/usb2p0_core_dual_core_0035.v,
// which is a LIBRARY of the avakar/usbcorev USB 1.1 device-core helpers. The
// pair covers the module `usb_recv` (the largest self-contained module in the
// file); see pair.json for why and for the submodules it pulls in.
#pragma once

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace usb2p0_core_dual_core_0035 {

struct Params {
  // Harness parameter: clk_48 cycles per USB full-speed bit (48 MHz / 12 MHz).
  // usb_clk_recovery expects this rate: a line transition restarts its 2-bit
  // counter, so a strobe lands every kBitSamples cycles.
  static constexpr int kBitSamples = 4;
  static constexpr int kClockHz = 48000000;
  // Power-on reset phase driven by the harness, in clk_48 cycles.
  static constexpr int kResetCycles = 4;
  // usb_reset_detect: continuous SE0 for 120 clk_48 cycles trips usb_rst.
  static constexpr int kResetSe0Cycles = 120;
};

// One USB full-speed line state as driven on the RTL's rx_j / rx_se0 pins.
// The RTL's `j` is the raw rx_j pin (high on J, multisample3-filtered);
// `se0` is the multisample5-filtered rx_se0 pin.
struct LineBit {
  bool j = true;     // rx_j pin: high on J
  bool se0 = false;  // rx_se0 pin: high on SE0
};

inline LineBit line_j() { return LineBit{true, false}; }
inline LineBit line_k() { return LineBit{false, false}; }
inline LineBit line_se0() { return LineBit{false, true}; }

inline std::ostream& operator<<(std::ostream& os, const LineBit& b) {
  return os << (b.se0 ? "S" : (b.j ? "J" : "K"));
}

inline std::ostream& operator<<(std::ostream& os, const std::vector<LineBit>& w) {
  os << "Wave{";
  for (const LineBit& b : w) {
    os << b;
  }
  return os << "}";
}

}  // namespace usb2p0_core_dual_core_0035
}  // namespace cbb_sc
