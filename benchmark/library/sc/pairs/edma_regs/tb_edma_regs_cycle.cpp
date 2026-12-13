// SPDX-License-Identifier: MIT

// Testbench for the edma_regs companion pair.
//
// Drives M_P, dumps build/stim.txt + build/sc_out.txt for the RTL co-simulation,
// and checks M_P against the M_A contract view on the same vectors.
//
// Cycle convention: inputs are driven at a clk negedge; registers commit at the
// next posedge; outputs are recorded at the following negedge.  Therefore the
// recorded stream satisfies out[n] = f(in[n]) on both sides, and the co-simulation
// harness samples after the posedge of the same line iteration.

#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "edma_regs_arch.h"
#include "edma_regs_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::edma_regs::Params;
using cbb_sc::edma_regs::EdmaRegsArch;
using cbb_sc::edma_regs::EdmaRegsContractView;
using cbb_sc::edma_regs::EdmaRegsCycle;
using cbb_sc::edma_regs::Request;
using cbb_sc::edma_regs::Response;
using cbb_sc::edma_regs::State;
using cbb_sc::edma_regs::EdmaRegsContractView;

namespace {
constexpr int kNumCycles = 38;
constexpr int kNumInputs = 13;
constexpr int kInputWidths[kNumInputs] = {1, 1, 64, Params::kPwHigh, 1, 64, Params::kPwHigh, 32, Params::kAw, Params::kAw, 4, 1, 1};
constexpr int kNumOutputs = 20;
constexpr int kOutputWidths[kNumOutputs] = {1, 1, 64, Params::kPwHigh, 1, 1, 1, 2, 5, 1, 1, 16, 16, 32, 32, 16, Params::kAw, Params::kAw, Params::kAw, Params::kAw};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(1);
  const std::uint64_t m1 = mask_of(1);
  const std::uint64_t m2 = mask_of(64);
  const std::uint64_t m3 = mask_of(Params::kPwHigh);
  const std::uint64_t m4 = mask_of(1);
  const std::uint64_t m5 = mask_of(64);
  const std::uint64_t m6 = mask_of(Params::kPwHigh);
  const std::uint64_t m7 = mask_of(32);
  const std::uint64_t m8 = mask_of(Params::kAw);
  const std::uint64_t m9 = mask_of(Params::kAw);
  const std::uint64_t m10 = mask_of(4);
  const std::uint64_t m11 = mask_of(1);
  const std::uint64_t m12 = mask_of(1);
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xADBEEF0000000007ull & m2;
    s[3] = 0x99DEull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xADBEEF0000000007ull & m2;
    s[3] = 0x99DEull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x100020000000107ull & m2;
    s[3] = 0x9900ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x100020000000107ull & m2;
    s[3] = 0x9900ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x300040000000207ull & m2;
    s[3] = 0x9900ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x300040000000207ull & m2;
    s[3] = 0x9900ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1111110000000307ull & m2;
    s[3] = 0x9911ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1111110000000307ull & m2;
    s[3] = 0x9911ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2222220000000407ull & m2;
    s[3] = 0x9922ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2222220000000407ull & m2;
    s[3] = 0x9922ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xFEBABE0000000707ull & m2;
    s[3] = 0x99CAull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xFEBABE0000000707ull & m2;
    s[3] = 0x99CAull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3344440000000807ull & m2;
    s[3] = 0x9933ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3344440000000807ull & m2;
    s[3] = 0x9933ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x5566660000000907ull & m2;
    s[3] = 0x9955ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x5566660000000907ull & m2;
    s[3] = 0x9955ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x6ull & m2;
    s[3] = 0x9900ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x6ull & m2;
    s[3] = 0x9900ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x10ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x100ull & m8;
    s[9] = 0x200ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x100ull & m8;
    s[9] = 0x200ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x21ull & m7;
    s[8] = 0x101ull & m8;
    s[9] = 0x201ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x21ull & m7;
    s[8] = 0x101ull & m8;
    s[9] = 0x201ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x22ull & m7;
    s[8] = 0x102ull & m8;
    s[9] = 0x202ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x22ull & m7;
    s[8] = 0x102ull & m8;
    s[9] = 0x202ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x23ull & m7;
    s[8] = 0x103ull & m8;
    s[9] = 0x203ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1234ull & m2;
    s[3] = 0x5678ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xAAAAull & m5;
    s[6] = 0xBBBBull & m6;
    s[7] = 0x23ull & m7;
    s[8] = 0x103ull & m8;
    s[9] = 0x203ull & m9;
    s[10] = 0x5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x30ull & m7;
    s[8] = 0x300ull & m8;
    s[9] = 0x400ull & m9;
    s[10] = 0x9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x1ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
    s[3] = lcg(state) & m3;
    s[4] = lcg(state) & m4;
    s[5] = lcg(state) & m5;
    s[6] = lcg(state) & m6;
    s[7] = lcg(state) & m7;
    s[8] = lcg(state) & m8;
    s[9] = lcg(state) & m9;
    s[10] = lcg(state) & m10;
    s[11] = lcg(state) & m11;
    s[12] = lcg(state) & m12;
    stim[static_cast<std::size_t>(cycle)] = s;
  }
  return stim;
}

std::string hex(std::uint64_t value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%llx", static_cast<unsigned long long>(value));
  return std::string(buffer);
}
}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> nreset{"nreset"};
  sc_core::sc_out<std::uint64_t> reg_access_in{"reg_access_in"};
  sc_core::sc_out<std::uint64_t> reg_packet_in_lo{"reg_packet_in_lo"};
  sc_core::sc_out<std::uint64_t> reg_packet_in_hi{"reg_packet_in_hi"};
  sc_core::sc_out<std::uint64_t> fetch_access{"fetch_access"};
  sc_core::sc_out<std::uint64_t> fetch_packet_lo{"fetch_packet_lo"};
  sc_core::sc_out<std::uint64_t> fetch_packet_hi{"fetch_packet_hi"};
  sc_core::sc_out<std::uint64_t> count{"count"};
  sc_core::sc_out<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_out<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_out<std::uint64_t> dma_state{"dma_state"};
  sc_core::sc_out<std::uint64_t> update{"update"};
  sc_core::sc_out<std::uint64_t> update2d{"update2d"};
  sc_core::sc_in<std::uint64_t> reg_wait_out{"reg_wait_out"};
  sc_core::sc_in<std::uint64_t> reg_access_out{"reg_access_out"};
  sc_core::sc_in<std::uint64_t> reg_packet_out_lo{"reg_packet_out_lo"};
  sc_core::sc_in<std::uint64_t> reg_packet_out_hi{"reg_packet_out_hi"};
  sc_core::sc_in<std::uint64_t> dma_en{"dma_en"};
  sc_core::sc_in<std::uint64_t> mastermode{"mastermode"};
  sc_core::sc_in<std::uint64_t> manualmode{"manualmode"};
  sc_core::sc_in<std::uint64_t> datamode{"datamode"};
  sc_core::sc_in<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_in<std::uint64_t> chainmode{"chainmode"};
  sc_core::sc_in<std::uint64_t> irq{"irq"};
  sc_core::sc_in<std::uint64_t> next_descr{"next_descr"};
  sc_core::sc_in<std::uint64_t> curr_descr{"curr_descr"};
  sc_core::sc_in<std::uint64_t> stride_reg{"stride_reg"};
  sc_core::sc_in<std::uint64_t> count_reg{"count_reg"};
  sc_core::sc_in<std::uint64_t> inner_count_reload{"inner_count_reload"};
  sc_core::sc_in<std::uint64_t> dstaddr_reg{"dstaddr_reg"};
  sc_core::sc_in<std::uint64_t> srcaddr_reg{"srcaddr_reg"};
  sc_core::sc_in<std::uint64_t> secure_base_reg{"secure_base_reg"};
  sc_core::sc_in<std::uint64_t> secure_mask_reg{"secure_mask_reg"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void drive(const Stim& s) {
    nreset.write(s[0] != 0);
    reg_access_in.write(s[1]);
    reg_packet_in_lo.write(s[2]);
    reg_packet_in_hi.write(s[3]);
    fetch_access.write(s[4]);
    fetch_packet_lo.write(s[5]);
    fetch_packet_hi.write(s[6]);
    count.write(s[7]);
    dstaddr.write(s[8]);
    srcaddr.write(s[9]);
    dma_state.write(s[10]);
    update.write(s[11]);
    update2d.write(s[12]);
  }

  void record(std::size_t index) {
    outs[index][0] = reg_wait_out.read();
    outs[index][1] = reg_access_out.read();
    outs[index][2] = reg_packet_out_lo.read();
    outs[index][3] = reg_packet_out_hi.read();
    outs[index][4] = dma_en.read();
    outs[index][5] = mastermode.read();
    outs[index][6] = manualmode.read();
    outs[index][7] = datamode.read();
    outs[index][8] = ctrlmode.read();
    outs[index][9] = chainmode.read();
    outs[index][10] = irq.read();
    outs[index][11] = next_descr.read();
    outs[index][12] = curr_descr.read();
    outs[index][13] = stride_reg.read();
    outs[index][14] = count_reg.read();
    outs[index][15] = inner_count_reload.read();
    outs[index][16] = dstaddr_reg.read();
    outs[index][17] = srcaddr_reg.read();
    outs[index][18] = secure_base_reg.read();
    outs[index][19] = secure_mask_reg.read();
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), Outs{});

    drive(stim[0]);

    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        record(static_cast<std::size_t>(n - 1));
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump(stim);
    check_contract_view(stim);
    check_corners();

    std::cout << "[sc] edma_regs M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << "\n";
    for (const Stim& s : stim) {
      char line[512];
      int used = 0;
      for (int i = 0; i < kNumInputs; ++i) {
        used += std::snprintf(line + used, sizeof(line) - static_cast<std::size_t>(used),
                                "%0*llx%s", (kInputWidths[i] + 3) / 4,
                                static_cast<unsigned long long>(s[static_cast<std::size_t>(i)]),
                                i + 1 == kNumInputs ? "\n" : " ");
      }
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[512];
      int used = 0;
      for (int i = 0; i < kNumOutputs; ++i) {
        used += std::snprintf(line + used, sizeof(line) - static_cast<std::size_t>(used),
                                "%0*llx%s", (kOutputWidths[i] + 3) / 4,
                                static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)][static_cast<std::size_t>(i)]),
                                i + 1 == kNumOutputs ? "\n" : " ");
      }
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    State ref;
    for (int n = 0; n < kNumCycles; ++n) {
      Request rq;
      rq.nreset = stim[static_cast<std::size_t>(n)][0];
      rq.reg_access_in = stim[static_cast<std::size_t>(n)][1];
      rq.reg_packet_in_lo = stim[static_cast<std::size_t>(n)][2];
      rq.reg_packet_in_hi = stim[static_cast<std::size_t>(n)][3];
      rq.fetch_access = stim[static_cast<std::size_t>(n)][4];
      rq.fetch_packet_lo = stim[static_cast<std::size_t>(n)][5];
      rq.fetch_packet_hi = stim[static_cast<std::size_t>(n)][6];
      rq.count = stim[static_cast<std::size_t>(n)][7];
      rq.dstaddr = stim[static_cast<std::size_t>(n)][8];
      rq.srcaddr = stim[static_cast<std::size_t>(n)][9];
      rq.dma_state = stim[static_cast<std::size_t>(n)][10];
      rq.update = stim[static_cast<std::size_t>(n)][11];
      rq.update2d = stim[static_cast<std::size_t>(n)][12];
      const Response want = EdmaRegsContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.reg_wait_out && outs[static_cast<std::size_t>(n)][1] == want.reg_access_out && outs[static_cast<std::size_t>(n)][2] == want.reg_packet_out_lo && outs[static_cast<std::size_t>(n)][3] == want.reg_packet_out_hi && outs[static_cast<std::size_t>(n)][4] == want.dma_en && outs[static_cast<std::size_t>(n)][5] == want.mastermode && outs[static_cast<std::size_t>(n)][6] == want.manualmode && outs[static_cast<std::size_t>(n)][7] == want.datamode && outs[static_cast<std::size_t>(n)][8] == want.ctrlmode && outs[static_cast<std::size_t>(n)][9] == want.chainmode && outs[static_cast<std::size_t>(n)][10] == want.irq && outs[static_cast<std::size_t>(n)][11] == want.next_descr && outs[static_cast<std::size_t>(n)][12] == want.curr_descr && outs[static_cast<std::size_t>(n)][13] == want.stride_reg && outs[static_cast<std::size_t>(n)][14] == want.count_reg && outs[static_cast<std::size_t>(n)][15] == want.inner_count_reload && outs[static_cast<std::size_t>(n)][16] == want.dstaddr_reg && outs[static_cast<std::size_t>(n)][17] == want.srcaddr_reg && outs[static_cast<std::size_t>(n)][18] == want.secure_base_reg && outs[static_cast<std::size_t>(n)][19] == want.secure_mask_reg,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.reg_wait_out));
    }
  }

  void check_corners() {

  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Outs> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<Request> req{"req"};
  sc_core::sc_fifo_in<Response> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    State ref;
    for (int i = 0; i < 8; ++i) {
      Request rq;
      rq.nreset = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.reg_access_in = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.reg_packet_in_lo = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.reg_packet_in_hi = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.fetch_access = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.fetch_packet_lo = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.fetch_packet_hi = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.count = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.dstaddr = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.srcaddr = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      rq.dma_state = static_cast<std::uint64_t>(i * 5 + 10) & mask_of(kInputWidths[10]);
      rq.update = static_cast<std::uint64_t>(i * 5 + 11) & mask_of(kInputWidths[11]);
      rq.update2d = static_cast<std::uint64_t>(i * 5 + 12) & mask_of(kInputWidths[12]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = EdmaRegsContractView<>::apply(ref, rq);
      expect(got.reg_wait_out == want.reg_wait_out && got.reg_access_out == want.reg_access_out && got.reg_packet_out_lo == want.reg_packet_out_lo && got.reg_packet_out_hi == want.reg_packet_out_hi && got.dma_en == want.dma_en && got.mastermode == want.mastermode && got.manualmode == want.manualmode && got.datamode == want.datamode && got.ctrlmode == want.ctrlmode && got.chainmode == want.chainmode && got.irq == want.irq && got.next_descr == want.next_descr && got.curr_descr == want.curr_descr && got.stride_reg == want.stride_reg && got.count_reg == want.count_reg && got.inner_count_reload == want.inner_count_reload && got.dstaddr_reg == want.dstaddr_reg && got.srcaddr_reg == want.srcaddr_reg && got.secure_base_reg == want.secure_base_reg && got.secure_mask_reg == want.secure_mask_reg, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] edma_regs M_A: " << failures << " failure(s)\n";
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> nreset{"nreset"};
  sc_core::sc_signal<std::uint64_t> reg_access_in{"reg_access_in"};
  sc_core::sc_signal<std::uint64_t> reg_packet_in_lo{"reg_packet_in_lo"};
  sc_core::sc_signal<std::uint64_t> reg_packet_in_hi{"reg_packet_in_hi"};
  sc_core::sc_signal<std::uint64_t> fetch_access{"fetch_access"};
  sc_core::sc_signal<std::uint64_t> fetch_packet_lo{"fetch_packet_lo"};
  sc_core::sc_signal<std::uint64_t> fetch_packet_hi{"fetch_packet_hi"};
  sc_core::sc_signal<std::uint64_t> count{"count"};
  sc_core::sc_signal<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_signal<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_signal<std::uint64_t> dma_state{"dma_state"};
  sc_core::sc_signal<std::uint64_t> update{"update"};
  sc_core::sc_signal<std::uint64_t> update2d{"update2d"};
  sc_core::sc_signal<std::uint64_t> reg_wait_out{"reg_wait_out"};
  sc_core::sc_signal<std::uint64_t> reg_access_out{"reg_access_out"};
  sc_core::sc_signal<std::uint64_t> reg_packet_out_lo{"reg_packet_out_lo"};
  sc_core::sc_signal<std::uint64_t> reg_packet_out_hi{"reg_packet_out_hi"};
  sc_core::sc_signal<std::uint64_t> dma_en{"dma_en"};
  sc_core::sc_signal<std::uint64_t> mastermode{"mastermode"};
  sc_core::sc_signal<std::uint64_t> manualmode{"manualmode"};
  sc_core::sc_signal<std::uint64_t> datamode{"datamode"};
  sc_core::sc_signal<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_signal<std::uint64_t> chainmode{"chainmode"};
  sc_core::sc_signal<std::uint64_t> irq{"irq"};
  sc_core::sc_signal<std::uint64_t> next_descr{"next_descr"};
  sc_core::sc_signal<std::uint64_t> curr_descr{"curr_descr"};
  sc_core::sc_signal<std::uint64_t> stride_reg{"stride_reg"};
  sc_core::sc_signal<std::uint64_t> count_reg{"count_reg"};
  sc_core::sc_signal<std::uint64_t> inner_count_reload{"inner_count_reload"};
  sc_core::sc_signal<std::uint64_t> dstaddr_reg{"dstaddr_reg"};
  sc_core::sc_signal<std::uint64_t> srcaddr_reg{"srcaddr_reg"};
  sc_core::sc_signal<std::uint64_t> secure_base_reg{"secure_base_reg"};
  sc_core::sc_signal<std::uint64_t> secure_mask_reg{"secure_mask_reg"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EdmaRegsCycle<> dut{"dut"};
  dut.clk(clk);
  dut.nreset(nreset);
  dut.reg_access_in(reg_access_in);
  dut.reg_packet_in_lo(reg_packet_in_lo);
  dut.reg_packet_in_hi(reg_packet_in_hi);
  dut.fetch_access(fetch_access);
  dut.fetch_packet_lo(fetch_packet_lo);
  dut.fetch_packet_hi(fetch_packet_hi);
  dut.count(count);
  dut.dstaddr(dstaddr);
  dut.srcaddr(srcaddr);
  dut.dma_state(dma_state);
  dut.update(update);
  dut.update2d(update2d);
  dut.reg_wait_out(reg_wait_out);
  dut.reg_access_out(reg_access_out);
  dut.reg_packet_out_lo(reg_packet_out_lo);
  dut.reg_packet_out_hi(reg_packet_out_hi);
  dut.dma_en(dma_en);
  dut.mastermode(mastermode);
  dut.manualmode(manualmode);
  dut.datamode(datamode);
  dut.ctrlmode(ctrlmode);
  dut.chainmode(chainmode);
  dut.irq(irq);
  dut.next_descr(next_descr);
  dut.curr_descr(curr_descr);
  dut.stride_reg(stride_reg);
  dut.count_reg(count_reg);
  dut.inner_count_reload(inner_count_reload);
  dut.dstaddr_reg(dstaddr_reg);
  dut.srcaddr_reg(srcaddr_reg);
  dut.secure_base_reg(secure_base_reg);
  dut.secure_mask_reg(secure_mask_reg);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.nreset(nreset);
  driver.reg_access_in(reg_access_in);
  driver.reg_packet_in_lo(reg_packet_in_lo);
  driver.reg_packet_in_hi(reg_packet_in_hi);
  driver.fetch_access(fetch_access);
  driver.fetch_packet_lo(fetch_packet_lo);
  driver.fetch_packet_hi(fetch_packet_hi);
  driver.count(count);
  driver.dstaddr(dstaddr);
  driver.srcaddr(srcaddr);
  driver.dma_state(dma_state);
  driver.update(update);
  driver.update2d(update2d);
  driver.reg_wait_out(reg_wait_out);
  driver.reg_access_out(reg_access_out);
  driver.reg_packet_out_lo(reg_packet_out_lo);
  driver.reg_packet_out_hi(reg_packet_out_hi);
  driver.dma_en(dma_en);
  driver.mastermode(mastermode);
  driver.manualmode(manualmode);
  driver.datamode(datamode);
  driver.ctrlmode(ctrlmode);
  driver.chainmode(chainmode);
  driver.irq(irq);
  driver.next_descr(next_descr);
  driver.curr_descr(curr_descr);
  driver.stride_reg(stride_reg);
  driver.count_reg(count_reg);
  driver.inner_count_reload(inner_count_reload);
  driver.dstaddr_reg(dstaddr_reg);
  driver.srcaddr_reg(srcaddr_reg);
  driver.secure_base_reg(secure_base_reg);
  driver.secure_mask_reg(secure_mask_reg);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
EdmaRegsArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] EDMA_REGS PAIR PASS\n"
                              : "[sc] EDMA_REGS PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
