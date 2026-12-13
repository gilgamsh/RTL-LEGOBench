// SPDX-License-Identifier: MIT

// Testbench for the edma_ctrl companion pair.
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

#include "edma_ctrl_arch.h"
#include "edma_ctrl_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::edma_ctrl::Params;
using cbb_sc::edma_ctrl::EdmaCtrlArch;
using cbb_sc::edma_ctrl::EdmaCtrlContractView;
using cbb_sc::edma_ctrl::EdmaCtrlCycle;
using cbb_sc::edma_ctrl::Request;
using cbb_sc::edma_ctrl::Response;
using cbb_sc::edma_ctrl::State;
using cbb_sc::edma_ctrl::EdmaCtrlContractView;

namespace {
constexpr int kNumCycles = 43;
constexpr int kNumInputs = 12;
constexpr int kInputWidths[kNumInputs] = {1, 1, 1, 1, 1, 32, 16, 16, 1, 1, 1, 1};
constexpr int kNumOutputs = 7;
constexpr int kOutputWidths[kNumOutputs] = {1, 64, Params::kPwHigh, 4, 1, 1, 1};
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
  const std::uint64_t m2 = mask_of(1);
  const std::uint64_t m3 = mask_of(1);
  const std::uint64_t m4 = mask_of(1);
  const std::uint64_t m5 = mask_of(32);
  const std::uint64_t m6 = mask_of(16);
  const std::uint64_t m7 = mask_of(16);
  const std::uint64_t m8 = mask_of(1);
  const std::uint64_t m9 = mask_of(1);
  const std::uint64_t m10 = mask_of(1);
  const std::uint64_t m11 = mask_of(1);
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
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x20003ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x2222ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x3333ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x3333ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x3333ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x1111ull & m6;
    s[7] = 0x3333ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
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
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x30002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x30002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x30002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x30002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x1ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x1ull & m11;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x0ull & m10;
    s[11] = 0x1ull & m11;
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
  sc_core::sc_out<std::uint64_t> dma_en{"dma_en"};
  sc_core::sc_out<std::uint64_t> chainmode{"chainmode"};
  sc_core::sc_out<std::uint64_t> manualmode{"manualmode"};
  sc_core::sc_out<std::uint64_t> mastermode{"mastermode"};
  sc_core::sc_out<std::uint64_t> count{"count"};
  sc_core::sc_out<std::uint64_t> curr_descr{"curr_descr"};
  sc_core::sc_out<std::uint64_t> next_descr{"next_descr"};
  sc_core::sc_out<std::uint64_t> reg_wait_in{"reg_wait_in"};
  sc_core::sc_out<std::uint64_t> access_in{"access_in"};
  sc_core::sc_out<std::uint64_t> wait_in{"wait_in"};
  sc_core::sc_out<std::uint64_t> sec_violation{"sec_violation"};
  sc_core::sc_in<std::uint64_t> fetch_access{"fetch_access"};
  sc_core::sc_in<std::uint64_t> fetch_packet_lo{"fetch_packet_lo"};
  sc_core::sc_in<std::uint64_t> fetch_packet_hi{"fetch_packet_hi"};
  sc_core::sc_in<std::uint64_t> dma_state{"dma_state"};
  sc_core::sc_in<std::uint64_t> update{"update"};
  sc_core::sc_in<std::uint64_t> update2d{"update2d"};
  sc_core::sc_in<std::uint64_t> master_active{"master_active"};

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
    dma_en.write(s[1]);
    chainmode.write(s[2]);
    manualmode.write(s[3]);
    mastermode.write(s[4]);
    count.write(s[5]);
    curr_descr.write(s[6]);
    next_descr.write(s[7]);
    reg_wait_in.write(s[8]);
    access_in.write(s[9]);
    wait_in.write(s[10]);
    sec_violation.write(s[11]);
  }

  void record(std::size_t index) {
    outs[index][0] = fetch_access.read();
    outs[index][1] = fetch_packet_lo.read();
    outs[index][2] = fetch_packet_hi.read();
    outs[index][3] = dma_state.read();
    outs[index][4] = update.read();
    outs[index][5] = update2d.read();
    outs[index][6] = master_active.read();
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

    std::cout << "[sc] edma_ctrl M_P: " << failures << " failure(s)\n";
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
      rq.dma_en = stim[static_cast<std::size_t>(n)][1];
      rq.chainmode = stim[static_cast<std::size_t>(n)][2];
      rq.manualmode = stim[static_cast<std::size_t>(n)][3];
      rq.mastermode = stim[static_cast<std::size_t>(n)][4];
      rq.count = stim[static_cast<std::size_t>(n)][5];
      rq.curr_descr = stim[static_cast<std::size_t>(n)][6];
      rq.next_descr = stim[static_cast<std::size_t>(n)][7];
      rq.reg_wait_in = stim[static_cast<std::size_t>(n)][8];
      rq.access_in = stim[static_cast<std::size_t>(n)][9];
      rq.wait_in = stim[static_cast<std::size_t>(n)][10];
      rq.sec_violation = stim[static_cast<std::size_t>(n)][11];
      const Response want = EdmaCtrlContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.fetch_access && outs[static_cast<std::size_t>(n)][1] == want.fetch_packet_lo && outs[static_cast<std::size_t>(n)][2] == want.fetch_packet_hi && outs[static_cast<std::size_t>(n)][3] == want.dma_state && outs[static_cast<std::size_t>(n)][4] == want.update && outs[static_cast<std::size_t>(n)][5] == want.update2d && outs[static_cast<std::size_t>(n)][6] == want.master_active,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.fetch_access));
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
      rq.dma_en = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.chainmode = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.manualmode = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.mastermode = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.count = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.curr_descr = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.next_descr = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.reg_wait_in = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.access_in = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      rq.wait_in = static_cast<std::uint64_t>(i * 5 + 10) & mask_of(kInputWidths[10]);
      rq.sec_violation = static_cast<std::uint64_t>(i * 5 + 11) & mask_of(kInputWidths[11]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = EdmaCtrlContractView<>::apply(ref, rq);
      expect(got.fetch_access == want.fetch_access && got.fetch_packet_lo == want.fetch_packet_lo && got.fetch_packet_hi == want.fetch_packet_hi && got.dma_state == want.dma_state && got.update == want.update && got.update2d == want.update2d && got.master_active == want.master_active, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] edma_ctrl M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> dma_en{"dma_en"};
  sc_core::sc_signal<std::uint64_t> chainmode{"chainmode"};
  sc_core::sc_signal<std::uint64_t> manualmode{"manualmode"};
  sc_core::sc_signal<std::uint64_t> mastermode{"mastermode"};
  sc_core::sc_signal<std::uint64_t> count{"count"};
  sc_core::sc_signal<std::uint64_t> curr_descr{"curr_descr"};
  sc_core::sc_signal<std::uint64_t> next_descr{"next_descr"};
  sc_core::sc_signal<std::uint64_t> reg_wait_in{"reg_wait_in"};
  sc_core::sc_signal<std::uint64_t> access_in{"access_in"};
  sc_core::sc_signal<std::uint64_t> wait_in{"wait_in"};
  sc_core::sc_signal<std::uint64_t> sec_violation{"sec_violation"};
  sc_core::sc_signal<std::uint64_t> fetch_access{"fetch_access"};
  sc_core::sc_signal<std::uint64_t> fetch_packet_lo{"fetch_packet_lo"};
  sc_core::sc_signal<std::uint64_t> fetch_packet_hi{"fetch_packet_hi"};
  sc_core::sc_signal<std::uint64_t> dma_state{"dma_state"};
  sc_core::sc_signal<std::uint64_t> update{"update"};
  sc_core::sc_signal<std::uint64_t> update2d{"update2d"};
  sc_core::sc_signal<std::uint64_t> master_active{"master_active"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EdmaCtrlCycle<> dut{"dut"};
  dut.clk(clk);
  dut.nreset(nreset);
  dut.dma_en(dma_en);
  dut.chainmode(chainmode);
  dut.manualmode(manualmode);
  dut.mastermode(mastermode);
  dut.count(count);
  dut.curr_descr(curr_descr);
  dut.next_descr(next_descr);
  dut.reg_wait_in(reg_wait_in);
  dut.access_in(access_in);
  dut.wait_in(wait_in);
  dut.sec_violation(sec_violation);
  dut.fetch_access(fetch_access);
  dut.fetch_packet_lo(fetch_packet_lo);
  dut.fetch_packet_hi(fetch_packet_hi);
  dut.dma_state(dma_state);
  dut.update(update);
  dut.update2d(update2d);
  dut.master_active(master_active);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.nreset(nreset);
  driver.dma_en(dma_en);
  driver.chainmode(chainmode);
  driver.manualmode(manualmode);
  driver.mastermode(mastermode);
  driver.count(count);
  driver.curr_descr(curr_descr);
  driver.next_descr(next_descr);
  driver.reg_wait_in(reg_wait_in);
  driver.access_in(access_in);
  driver.wait_in(wait_in);
  driver.sec_violation(sec_violation);
  driver.fetch_access(fetch_access);
  driver.fetch_packet_lo(fetch_packet_lo);
  driver.fetch_packet_hi(fetch_packet_hi);
  driver.dma_state(dma_state);
  driver.update(update);
  driver.update2d(update2d);
  driver.master_active(master_active);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
EdmaCtrlArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] EDMA_CTRL PAIR PASS\n"
                              : "[sc] EDMA_CTRL PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
