// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Shared helpers for the per-module SystemC companion pairs in
// `benchmark/library/sc`. Companions are authored artifacts: they describe a
// frozen `benchmark/library` module and are never agent-visible inputs.
#pragma once

#include <systemc>

#include <cstdint>

namespace cbb_sc {

// Contract revision a companion pair was authored against. A contract edit
// that changes behaviour invalidates the pair; the pair manifest records it.
inline constexpr const char* kPairSchema = "cbb_sc_pair/v1";

// $clog2 for compile-time widths.
constexpr int clog2(int value) {
  int bits = 0;
  while ((1 << bits) < value) {
    ++bits;
  }
  return bits;
}

constexpr std::uint64_t mask_of(int width) {
  return width >= 64 ? ~std::uint64_t{0} : ((std::uint64_t{1} << width) - 1);
}

constexpr std::uint64_t reverse_bits(std::uint64_t value, int width) {
  std::uint64_t out = 0;
  for (int i = 0; i < width; ++i) {
    out = (out << 1) | ((value >> i) & 1u);
  }
  return out;
}

// Free-running clock. Both companions and every testbench share it so that a
// single 10 ns period (5 ns half period) defines the cycle convention:
// posedges at 5, 15, 25 ns; negedges at 10, 20, 30 ns.
SC_MODULE(ScClock) {
  sc_core::sc_out<bool> clk{"clk"};

  SC_HAS_PROCESS(ScClock);
  explicit ScClock(sc_core::sc_module_name name,
                   sc_core::sc_time half_period = sc_core::sc_time(5, sc_core::SC_NS))
      : sc_core::sc_module(name), half_period_(half_period) {
    SC_THREAD(run);
  }

 private:
  void run() {
    clk.write(false);
    while (true) {
      wait(half_period_);
      clk.write(true);
      wait(half_period_);
      clk.write(false);
    }
  }

  sc_core::sc_time half_period_;
};

}  // namespace cbb_sc
