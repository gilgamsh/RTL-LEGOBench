// SPDX-License-Identifier: MIT

// Testbench for the noobs_cpu_execute companion pair.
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

#include "noobs_cpu_execute_arch.h"
#include "noobs_cpu_execute_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::noobs_cpu_execute::Params;
using cbb_sc::noobs_cpu_execute::ExecuteArch;
using cbb_sc::noobs_cpu_execute::ExecuteContractView;
using cbb_sc::noobs_cpu_execute::ExecuteCycle;
using cbb_sc::noobs_cpu_execute::Request;
using cbb_sc::noobs_cpu_execute::Response;
using cbb_sc::noobs_cpu_execute::State;
using cbb_sc::noobs_cpu_execute::ExecuteContractView;

namespace {
constexpr int kNumCycles = 82;
constexpr int kNumInputs = 20;
constexpr int kInputWidths[kNumInputs] = {1, 32, 1, 1, 3, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kAddrWidth, 1, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, 1, 2, Params::kAddrWidth, 4, Params::kDataWidth};
constexpr int kNumOutputs = 14;
constexpr int kOutputWidths[kNumOutputs] = {Params::kDataWidth, 1, Params::kDataWidth, 2, 1, Params::kAddrWidth, Params::kDataWidth, 1, 1, 1, 1, Params::kAddrWidth, 1, Params::kDataWidth};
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
  const std::uint64_t m1 = mask_of(32);
  const std::uint64_t m2 = mask_of(1);
  const std::uint64_t m3 = mask_of(1);
  const std::uint64_t m4 = mask_of(3);
  const std::uint64_t m5 = mask_of(Params::kDataWidth);
  const std::uint64_t m6 = mask_of(Params::kDataWidth);
  const std::uint64_t m7 = mask_of(Params::kDataWidth);
  const std::uint64_t m8 = mask_of(Params::kDataWidth);
  const std::uint64_t m9 = mask_of(Params::kDataWidth);
  const std::uint64_t m10 = mask_of(Params::kAddrWidth);
  const std::uint64_t m11 = mask_of(1);
  const std::uint64_t m12 = mask_of(Params::kDataWidth);
  const std::uint64_t m13 = mask_of(Params::kDataWidth);
  const std::uint64_t m14 = mask_of(Params::kDataWidth);
  const std::uint64_t m15 = mask_of(1);
  const std::uint64_t m16 = mask_of(2);
  const std::uint64_t m17 = mask_of(Params::kAddrWidth);
  const std::uint64_t m18 = mask_of(4);
  const std::uint64_t m19 = mask_of(Params::kDataWidth);
  int cycle = 0;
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
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x0ull & m19;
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
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x0ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0x11ull & m5;
    s[6] = 0x22ull & m6;
    s[7] = 0x33ull & m7;
    s[8] = 0x44ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x345ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x55ull & m12;
    s[13] = 0x66ull & m13;
    s[14] = 0x77ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x100ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0x88ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0x11ull & m5;
    s[6] = 0x22ull & m6;
    s[7] = 0x33ull & m7;
    s[8] = 0x44ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x346ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x55ull & m12;
    s[13] = 0x66ull & m13;
    s[14] = 0x77ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x101ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0x88ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x756Bull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0xE4ull & m5;
    s[6] = 0xBCull & m6;
    s[7] = 0x8Aull & m7;
    s[8] = 0xACull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0x147ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xE4ull & m12;
    s[13] = 0xC7ull & m13;
    s[14] = 0x93ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0x27ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xAA92ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0xADull & m6;
    s[7] = 0x93ull & m7;
    s[8] = 0x88ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x6B5ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x9Full & m12;
    s[13] = 0x40ull & m13;
    s[14] = 0xD4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x5ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0x4Bull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2716ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0xFEull & m5;
    s[6] = 0x30ull & m6;
    s[7] = 0xE6ull & m7;
    s[8] = 0x56ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0xE0Dull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x83ull & m12;
    s[13] = 0x6Full & m13;
    s[14] = 0xC4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0x5Bull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xF5D8ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xC9ull & m5;
    s[6] = 0xA3ull & m6;
    s[7] = 0x9Cull & m7;
    s[8] = 0x60ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x586ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x3Full & m12;
    s[13] = 0x11ull & m13;
    s[14] = 0x3ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0xFFFull & m17;
    s[18] = 0x4ull & m18;
    s[19] = 0x87ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x88BFull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x56ull & m5;
    s[6] = 0x3Dull & m6;
    s[7] = 0xFEull & m7;
    s[8] = 0xC5ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0xFEDull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xCFull & m12;
    s[13] = 0xD8ull & m13;
    s[14] = 0xCCull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x5ull & m17;
    s[18] = 0x5ull & m18;
    s[19] = 0xB6ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1AF0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0xBFull & m5;
    s[6] = 0x92ull & m6;
    s[7] = 0xDEull & m7;
    s[8] = 0x4Dull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x932ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xFAull & m12;
    s[13] = 0xCAull & m13;
    s[14] = 0x6ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0xB7ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xF4C7ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0x46ull & m5;
    s[6] = 0xA6ull & m6;
    s[7] = 0x29ull & m7;
    s[8] = 0x91ull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x9A3ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xDAull & m12;
    s[13] = 0x50ull & m13;
    s[14] = 0xE3ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0xECull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x24A5ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x31ull & m5;
    s[6] = 0xC5ull & m6;
    s[7] = 0x67ull & m7;
    s[8] = 0x42ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x361ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x97ull & m12;
    s[13] = 0xECull & m13;
    s[14] = 0xDDull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x5ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6601ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x48ull & m5;
    s[6] = 0x54ull & m6;
    s[7] = 0xDBull & m7;
    s[8] = 0xFEull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xB8Cull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x8Bull & m12;
    s[13] = 0x1Full & m13;
    s[14] = 0xD4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0x20ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xA952ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x8Eull & m5;
    s[6] = 0xEull & m6;
    s[7] = 0x41ull & m7;
    s[8] = 0x23ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x2FEull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x5Bull & m12;
    s[13] = 0xFBull & m13;
    s[14] = 0x9Eull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0xFEull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1DE0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x68ull & m5;
    s[6] = 0xE9ull & m6;
    s[7] = 0x7Full & m7;
    s[8] = 0xC5ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x6EAull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x12ull & m12;
    s[13] = 0x8Bull & m13;
    s[14] = 0xC3ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x8ull & m18;
    s[19] = 0xC6ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9519ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0x6Eull & m5;
    s[6] = 0x48ull & m6;
    s[7] = 0xBull & m7;
    s[8] = 0x6ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x52Cull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xF7ull & m12;
    s[13] = 0xCFull & m13;
    s[14] = 0xCAull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0xF5ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB376ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x89ull & m5;
    s[6] = 0x66ull & m6;
    s[7] = 0xD3ull & m7;
    s[8] = 0xFDull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xE57ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xD5ull & m12;
    s[13] = 0xE9ull & m13;
    s[14] = 0x17ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0x93ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xC9B3ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0xB3ull & m5;
    s[6] = 0xA7ull & m6;
    s[7] = 0x52ull & m7;
    s[8] = 0x58ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x20Eull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xA6ull & m12;
    s[13] = 0xB3ull & m13;
    s[14] = 0xBEull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0xD8ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE4BEull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x90ull & m5;
    s[6] = 0x3Cull & m6;
    s[7] = 0xFCull & m7;
    s[8] = 0x1Eull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0xF76ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x46ull & m12;
    s[13] = 0xA6ull & m13;
    s[14] = 0xE7ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x5ull & m17;
    s[18] = 0x4ull & m18;
    s[19] = 0xBFull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6A82ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0x5ull & m5;
    s[6] = 0x48ull & m6;
    s[7] = 0xFDull & m7;
    s[8] = 0x48ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x7A1ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x23ull & m12;
    s[13] = 0x9Full & m13;
    s[14] = 0xFAull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0xFFFull & m17;
    s[18] = 0x5ull & m18;
    s[19] = 0x26ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x8D79ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x9Cull & m5;
    s[6] = 0x67ull & m6;
    s[7] = 0x2Dull & m7;
    s[8] = 0xC2ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xEull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x8ull & m12;
    s[13] = 0xEAull & m13;
    s[14] = 0xE5ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0x10ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9ED3ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0x5Aull & m5;
    s[6] = 0x3Bull & m6;
    s[7] = 0x5Dull & m7;
    s[8] = 0x9Bull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0xC04ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x5Bull & m12;
    s[13] = 0x99ull & m13;
    s[14] = 0x12ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0xFFFull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0xE0ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x48A5ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0x4Aull & m5;
    s[6] = 0x4Cull & m6;
    s[7] = 0x2ull & m7;
    s[8] = 0x6ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0xFCDull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x2Dull & m12;
    s[13] = 0x5Cull & m13;
    s[14] = 0x59ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x31ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xAD7Full & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0xBCull & m5;
    s[6] = 0x8Aull & m6;
    s[7] = 0x3Eull & m7;
    s[8] = 0x59ull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x2FEull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xD8ull & m12;
    s[13] = 0x40ull & m13;
    s[14] = 0x27ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x3ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0xB6ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9B82ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0x2Full & m5;
    s[6] = 0x3Dull & m6;
    s[7] = 0x1Cull & m7;
    s[8] = 0x15ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0xBFFull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xCCull & m12;
    s[13] = 0x44ull & m13;
    s[14] = 0xBull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0x60ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x8BAAull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0xE1ull & m5;
    s[6] = 0x94ull & m6;
    s[7] = 0x7Cull & m7;
    s[8] = 0x1Aull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xB6Bull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x74ull & m12;
    s[13] = 0x9Dull & m13;
    s[14] = 0xC2ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x8ull & m18;
    s[19] = 0xE4ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xBFE7ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0xD9ull & m5;
    s[6] = 0x7Dull & m6;
    s[7] = 0xBFull & m7;
    s[8] = 0xE8ull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0x1Full & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x4Full & m12;
    s[13] = 0x51ull & m13;
    s[14] = 0xAull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0xB8ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE641ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x6ull & m5;
    s[6] = 0xB2ull & m6;
    s[7] = 0x6ull & m7;
    s[8] = 0x61ull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x7CFull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xDBull & m12;
    s[13] = 0xA2ull & m13;
    s[14] = 0x66ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0xBEull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xCA7ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0x9ull & m5;
    s[6] = 0xEDull & m6;
    s[7] = 0x6Eull & m7;
    s[8] = 0x71ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0xABAull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x3Cull & m12;
    s[13] = 0x62ull & m13;
    s[14] = 0xF3ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0x83ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5E88ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0x25ull & m5;
    s[6] = 0x25ull & m6;
    s[7] = 0xB1ull & m7;
    s[8] = 0x92ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x799ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x53ull & m12;
    s[13] = 0x62ull & m13;
    s[14] = 0x4Full & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x4ull & m18;
    s[19] = 0x9Cull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB7Aull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x92ull & m5;
    s[6] = 0x56ull & m6;
    s[7] = 0xC2ull & m7;
    s[8] = 0x77ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x94Aull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x4ull & m12;
    s[13] = 0xEull & m13;
    s[14] = 0x10ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x5ull & m18;
    s[19] = 0x59ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xDB03ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0xD6ull & m5;
    s[6] = 0xFCull & m6;
    s[7] = 0xEull & m7;
    s[8] = 0xC6ull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0x90Cull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xD0ull & m12;
    s[13] = 0xEDull & m13;
    s[14] = 0x1Cull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0x26ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3F65ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0x72ull & m5;
    s[6] = 0xB6ull & m6;
    s[7] = 0x2Bull & m7;
    s[8] = 0xFAull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0xB63ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xD4ull & m12;
    s[13] = 0xDCull & m13;
    s[14] = 0xB4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0xCBull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2720ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x45ull & m5;
    s[6] = 0x89ull & m6;
    s[7] = 0x7Cull & m7;
    s[8] = 0xC4ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0xBF9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x58ull & m12;
    s[13] = 0x26ull & m13;
    s[14] = 0x7Full & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0xFFFull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x21ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3004ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0xF8ull & m5;
    s[6] = 0xE0ull & m6;
    s[7] = 0xCAull & m7;
    s[8] = 0x67ull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0xE9Dull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xA3ull & m12;
    s[13] = 0xF2ull & m13;
    s[14] = 0x76ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x3ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0x7Eull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xAB8Aull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0x2Eull & m5;
    s[6] = 0x7Full & m6;
    s[7] = 0x7Full & m7;
    s[8] = 0x9Bull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0xB72ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x9Eull & m12;
    s[13] = 0x3Dull & m13;
    s[14] = 0xF5ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0x84ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x43EDull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0x6ull & m5;
    s[6] = 0xCAull & m6;
    s[7] = 0xA8ull & m7;
    s[8] = 0xBEull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xE92ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xC5ull & m12;
    s[13] = 0xD5ull & m13;
    s[14] = 0xC5ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0x8ull & m18;
    s[19] = 0x35ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1A52ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0xFDull & m5;
    s[6] = 0x3Dull & m6;
    s[7] = 0x66ull & m7;
    s[8] = 0xCDull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x3B6ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x40ull & m12;
    s[13] = 0xCCull & m13;
    s[14] = 0xB2ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0x20ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x855Cull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0xF6ull & m5;
    s[6] = 0x31ull & m6;
    s[7] = 0x4Bull & m7;
    s[8] = 0xADull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xC8Eull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xCEull & m12;
    s[13] = 0x5Bull & m13;
    s[14] = 0x6Aull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x5ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0xA5ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6D31ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xB8ull & m5;
    s[6] = 0xAEull & m6;
    s[7] = 0x17ull & m7;
    s[8] = 0x22ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0x54Full & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xD7ull & m12;
    s[13] = 0xA5ull & m13;
    s[14] = 0xE3ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x5ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0x99ull & m19;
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
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x0ull & m19;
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
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x0ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x26BFull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0xBFull & m5;
    s[6] = 0x11ull & m6;
    s[7] = 0x2Bull & m7;
    s[8] = 0xDAull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x98Aull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x2Bull & m12;
    s[13] = 0x25ull & m13;
    s[14] = 0xE6ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x100ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0x28ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB52Dull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0xCDull & m5;
    s[6] = 0x24ull & m6;
    s[7] = 0xCBull & m7;
    s[8] = 0xF6ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x196ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xEAull & m12;
    s[13] = 0xCAull & m13;
    s[14] = 0x14ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0xA7ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3841ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0xC0ull & m5;
    s[6] = 0x38ull & m6;
    s[7] = 0xC3ull & m7;
    s[8] = 0xE7ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xC3Dull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x26ull & m12;
    s[13] = 0x43ull & m13;
    s[14] = 0x7Full & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0xDCull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB3C8ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0x7Bull & m5;
    s[6] = 0xCCull & m6;
    s[7] = 0x5Cull & m7;
    s[8] = 0x87ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0x8D4ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x4Cull & m12;
    s[13] = 0x59ull & m13;
    s[14] = 0xACull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0xDFull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5D83ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xFull & m5;
    s[6] = 0x6Full & m6;
    s[7] = 0x45ull & m7;
    s[8] = 0x59ull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x9F2ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xCBull & m12;
    s[13] = 0x8ull & m13;
    s[14] = 0x68ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0xDCull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB46Eull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0xDEull & m5;
    s[6] = 0x62ull & m6;
    s[7] = 0x7ull & m7;
    s[8] = 0x87ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x3E7ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x61ull & m12;
    s[13] = 0xA2ull & m13;
    s[14] = 0x80ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x8ull & m18;
    s[19] = 0x30ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD007ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0xDCull & m5;
    s[6] = 0xAull & m6;
    s[7] = 0x1Aull & m7;
    s[8] = 0xDEull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x993ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x47ull & m12;
    s[13] = 0xECull & m13;
    s[14] = 0x68ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0x3Full & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9ED6ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0xFFull & m5;
    s[6] = 0xA0ull & m6;
    s[7] = 0x98ull & m7;
    s[8] = 0x26ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xFDull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xA5ull & m12;
    s[13] = 0x5Dull & m13;
    s[14] = 0xD6ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0x28ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x31BFull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0x2Dull & m5;
    s[6] = 0x4Dull & m6;
    s[7] = 0xBAull & m7;
    s[8] = 0x96ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xB40ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x7Eull & m12;
    s[13] = 0xCEull & m13;
    s[14] = 0x4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0x65ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x4A9Bull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0xD3ull & m6;
    s[7] = 0x4Aull & m7;
    s[8] = 0xB7ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0xE72ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xA5ull & m12;
    s[13] = 0x64ull & m13;
    s[14] = 0xFBull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0xFFFull & m17;
    s[18] = 0x4ull & m18;
    s[19] = 0x64ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5D65ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0x2Cull & m5;
    s[6] = 0x46ull & m6;
    s[7] = 0x66ull & m7;
    s[8] = 0xADull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0xBECull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xD7ull & m12;
    s[13] = 0x6Dull & m13;
    s[14] = 0x6Bull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x5ull & m18;
    s[19] = 0x72ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x27C9ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0x89ull & m5;
    s[6] = 0x67ull & m6;
    s[7] = 0x83ull & m7;
    s[8] = 0x89ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0xE35ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xEEull & m12;
    s[13] = 0xDAull & m13;
    s[14] = 0x20ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0xACull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x4815ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x6Dull & m5;
    s[6] = 0xACull & m6;
    s[7] = 0x8Aull & m7;
    s[8] = 0x82ull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0x10Full & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xDDull & m12;
    s[13] = 0x78ull & m13;
    s[14] = 0x8Bull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0x6Bull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x993Aull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0x50ull & m5;
    s[6] = 0x61ull & m6;
    s[7] = 0x51ull & m7;
    s[8] = 0x19ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0xF6Eull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xE3ull & m12;
    s[13] = 0x2Eull & m13;
    s[14] = 0x5Cull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x24ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xAB4ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0x3Eull & m5;
    s[6] = 0xEBull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x6Cull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x194ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xD2ull & m12;
    s[13] = 0x87ull & m13;
    s[14] = 0x76ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0xBBull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9164ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0xE1ull & m5;
    s[6] = 0xCFull & m6;
    s[7] = 0x91ull & m7;
    s[8] = 0x95ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x5B9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xFAull & m12;
    s[13] = 0x26ull & m13;
    s[14] = 0x66ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0x5Full & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3066ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0xD8ull & m5;
    s[6] = 0xB0ull & m6;
    s[7] = 0x8ull & m7;
    s[8] = 0xB3ull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0x60Bull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xFDull & m12;
    s[13] = 0xE5ull & m13;
    s[14] = 0x7Aull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x100ull & m17;
    s[18] = 0x8ull & m18;
    s[19] = 0x9Full & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1A82ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0xB1ull & m5;
    s[6] = 0x9Bull & m6;
    s[7] = 0xB0ull & m7;
    s[8] = 0x5Dull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xFE3ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x80ull & m12;
    s[13] = 0x18ull & m13;
    s[14] = 0x38ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0xB2ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x21E5ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x68ull & m5;
    s[6] = 0x95ull & m6;
    s[7] = 0x84ull & m7;
    s[8] = 0xE0ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x158ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x9Eull & m12;
    s[13] = 0xBEull & m13;
    s[14] = 0xC1ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0xFAull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x61BFull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0x91ull & m5;
    s[6] = 0x53ull & m6;
    s[7] = 0x84ull & m7;
    s[8] = 0x25ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xCC6ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x78ull & m12;
    s[13] = 0x15ull & m13;
    s[14] = 0xB5ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0xBBull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE51ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x6ull & m4;
    s[5] = 0xDBull & m5;
    s[6] = 0x18ull & m6;
    s[7] = 0xDAull & m7;
    s[8] = 0xD6ull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0xB9Bull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x50ull & m12;
    s[13] = 0xEEull & m13;
    s[14] = 0x3Dull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x100ull & m17;
    s[18] = 0x4ull & m18;
    s[19] = 0x36ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD836ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x4Full & m5;
    s[6] = 0xDEull & m6;
    s[7] = 0x40ull & m7;
    s[8] = 0xF5ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x13Aull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x2Eull & m12;
    s[13] = 0x76ull & m13;
    s[14] = 0xA8ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x5ull & m18;
    s[19] = 0xBBull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE423ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0x61ull & m5;
    s[6] = 0xCull & m6;
    s[7] = 0xD2ull & m7;
    s[8] = 0x7Dull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x632ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xE9ull & m12;
    s[13] = 0x31ull & m13;
    s[14] = 0x4Cull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0xF3ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xA371ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0xCBull & m5;
    s[6] = 0x5Aull & m6;
    s[7] = 0x33ull & m7;
    s[8] = 0xBAull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0xCF9ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x27ull & m12;
    s[13] = 0xE9ull & m13;
    s[14] = 0x9ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0xCull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6CDFull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x3ull & m4;
    s[5] = 0x6ull & m5;
    s[6] = 0xB5ull & m6;
    s[7] = 0x28ull & m7;
    s[8] = 0xD6ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xDBDull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x7Dull & m12;
    s[13] = 0x17ull & m13;
    s[14] = 0x6Cull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x7Full & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x49F1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0x2ull & m5;
    s[6] = 0xCBull & m6;
    s[7] = 0xBEull & m7;
    s[8] = 0x63ull & m8;
    s[9] = 0x22ull & m9;
    s[10] = 0x675ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x33ull & m12;
    s[13] = 0xEAull & m13;
    s[14] = 0xB8ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x4ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0x52ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xC0A1ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x7ull & m4;
    s[5] = 0x96ull & m5;
    s[6] = 0xA1ull & m6;
    s[7] = 0x70ull & m7;
    s[8] = 0x2Bull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x406ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xA8ull & m12;
    s[13] = 0x4Eull & m13;
    s[14] = 0xF4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0x42ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE10Bull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x7Bull & m5;
    s[6] = 0xA3ull & m6;
    s[7] = 0x36ull & m7;
    s[8] = 0x12ull & m8;
    s[9] = 0x20ull & m9;
    s[10] = 0xE29ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0xA3ull & m12;
    s[13] = 0x41ull & m13;
    s[14] = 0x58ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x8ull & m18;
    s[19] = 0x19ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x728Bull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x9Bull & m5;
    s[6] = 0xADull & m6;
    s[7] = 0xBull & m7;
    s[8] = 0x6Bull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0xCEFull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x51ull & m12;
    s[13] = 0xABull & m13;
    s[14] = 0xDCull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x1ull & m17;
    s[18] = 0x1ull & m18;
    s[19] = 0xE3ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x963Dull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x2ull & m4;
    s[5] = 0xDDull & m5;
    s[6] = 0x18ull & m6;
    s[7] = 0x56ull & m7;
    s[8] = 0x51ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0xD5Bull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x6Dull & m12;
    s[13] = 0x45ull & m13;
    s[14] = 0x2ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x2ull & m18;
    s[19] = 0x9Eull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5F9Dull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0xF0ull & m5;
    s[6] = 0xD1ull & m6;
    s[7] = 0xD4ull & m7;
    s[8] = 0x2Bull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x7C4ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0xB8ull & m12;
    s[13] = 0x68ull & m13;
    s[14] = 0x8Cull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x6ull & m17;
    s[18] = 0x3ull & m18;
    s[19] = 0xE5ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x946Eull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0xB1ull & m5;
    s[6] = 0xFEull & m6;
    s[7] = 0xC4ull & m7;
    s[8] = 0xEFull & m8;
    s[9] = 0x2ull & m9;
    s[10] = 0x2EDull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x9Aull & m12;
    s[13] = 0x73ull & m13;
    s[14] = 0xEFull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x3ull & m17;
    s[18] = 0x4ull & m18;
    s[19] = 0x34ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xBC1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x4ull & m4;
    s[5] = 0xBCull & m5;
    s[6] = 0x36ull & m6;
    s[7] = 0xC5ull & m7;
    s[8] = 0xF4ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x793ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x38ull & m12;
    s[13] = 0x30ull & m13;
    s[14] = 0xD4ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x2ull & m17;
    s[18] = 0x5ull & m18;
    s[19] = 0x4ull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5850ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x8Dull & m5;
    s[6] = 0x9Full & m6;
    s[7] = 0xCFull & m7;
    s[8] = 0xF6ull & m8;
    s[9] = 0x1ull & m9;
    s[10] = 0x21ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x7Eull & m12;
    s[13] = 0x79ull & m13;
    s[14] = 0xC3ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x6ull & m18;
    s[19] = 0x4Full & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3DACull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x6Dull & m5;
    s[6] = 0x76ull & m6;
    s[7] = 0xE2ull & m7;
    s[8] = 0xB1ull & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0xA56ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x23ull & m12;
    s[13] = 0xD0ull & m13;
    s[14] = 0x6Dull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x2ull & m16;
    s[17] = 0x3ull & m17;
    s[18] = 0x7ull & m18;
    s[19] = 0x1Full & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xA53Bull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x4Cull & m5;
    s[6] = 0xCCull & m6;
    s[7] = 0x83ull & m7;
    s[8] = 0x2Full & m8;
    s[9] = 0xFFull & m9;
    s[10] = 0x7B6ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x58ull & m12;
    s[13] = 0xC7ull & m13;
    s[14] = 0x9ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x7ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x1Aull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1426ull & m1;
    s[2] = 0x4ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0xA2ull & m5;
    s[6] = 0x46ull & m6;
    s[7] = 0x82ull & m7;
    s[8] = 0x4ull & m8;
    s[9] = 0x3ull & m9;
    s[10] = 0x56ull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x7ull & m12;
    s[13] = 0xB3ull & m13;
    s[14] = 0xFull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x3ull & m16;
    s[17] = 0x3ull & m17;
    s[18] = 0xAull & m18;
    s[19] = 0x9Aull & m19;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5DD2ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x9Dull & m5;
    s[6] = 0x74ull & m6;
    s[7] = 0xF6ull & m7;
    s[8] = 0xB7ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x3BCull & m10;
    s[11] = 0x1ull & m11;
    s[12] = 0x31ull & m12;
    s[13] = 0xD1ull & m13;
    s[14] = 0xB5ull & m14;
    s[15] = 0x1ull & m15;
    s[16] = 0x1ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x9ull & m18;
    s[19] = 0x1ull & m19;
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
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x0ull & m19;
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
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    s[15] = 0x0ull & m15;
    s[16] = 0x0ull & m16;
    s[17] = 0x0ull & m17;
    s[18] = 0x0ull & m18;
    s[19] = 0x0ull & m19;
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
    s[13] = lcg(state) & m13;
    s[14] = lcg(state) & m14;
    s[15] = lcg(state) & m15;
    s[16] = lcg(state) & m16;
    s[17] = lcg(state) & m17;
    s[18] = lcg(state) & m18;
    s[19] = lcg(state) & m19;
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
  sc_core::sc_out<bool> reset_{"reset_"};
  sc_core::sc_out<std::uint64_t> cycle_counter{"cycle_counter"};
  sc_core::sc_out<std::uint64_t> print_en{"print_en"};
  sc_core::sc_out<std::uint64_t> latch_ret_addr{"latch_ret_addr"};
  sc_core::sc_out<std::uint64_t> sp_msb_10_8{"sp_msb_10_8"};
  sc_core::sc_out<std::uint64_t> reg0{"reg0"};
  sc_core::sc_out<std::uint64_t> reg1{"reg1"};
  sc_core::sc_out<std::uint64_t> reg2{"reg2"};
  sc_core::sc_out<std::uint64_t> reg3{"reg3"};
  sc_core::sc_out<std::uint64_t> cr{"cr"};
  sc_core::sc_out<std::uint64_t> next_addr{"next_addr"};
  sc_core::sc_out<std::uint64_t> execute_en{"execute_en"};
  sc_core::sc_out<std::uint64_t> reg_src0_data{"reg_src0_data"};
  sc_core::sc_out<std::uint64_t> reg_src1_data{"reg_src1_data"};
  sc_core::sc_out<std::uint64_t> imm_data{"imm_data"};
  sc_core::sc_out<std::uint64_t> imm_data_vld{"imm_data_vld"};
  sc_core::sc_out<std::uint64_t> dst_reg{"dst_reg"};
  sc_core::sc_out<std::uint64_t> dst_addr{"dst_addr"};
  sc_core::sc_out<std::uint64_t> exec_ctrl{"exec_ctrl"};
  sc_core::sc_out<std::uint64_t> d_mem_data_in{"d_mem_data_in"};
  sc_core::sc_in<std::uint64_t> cr_update{"cr_update"};
  sc_core::sc_in<std::uint64_t> cr_update_en{"cr_update_en"};
  sc_core::sc_in<std::uint64_t> reg_wr_data{"reg_wr_data"};
  sc_core::sc_in<std::uint64_t> reg_wr_sel{"reg_wr_sel"};
  sc_core::sc_in<std::uint64_t> reg_wr_en{"reg_wr_en"};
  sc_core::sc_in<std::uint64_t> d_mem_addr{"d_mem_addr"};
  sc_core::sc_in<std::uint64_t> d_mem_data_out{"d_mem_data_out"};
  sc_core::sc_in<std::uint64_t> d_mem_en{"d_mem_en"};
  sc_core::sc_in<std::uint64_t> d_mem_rd{"d_mem_rd"};
  sc_core::sc_in<std::uint64_t> d_mem_wr{"d_mem_wr"};
  sc_core::sc_in<std::uint64_t> pc_branch{"pc_branch"};
  sc_core::sc_in<std::uint64_t> ret_addr{"ret_addr"};
  sc_core::sc_in<std::uint64_t> ret_addr_en{"ret_addr_en"};
  sc_core::sc_in<std::uint64_t> status_reg{"status_reg"};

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
    reset_.write(s[0] != 0);
    cycle_counter.write(s[1]);
    print_en.write(s[2]);
    latch_ret_addr.write(s[3]);
    sp_msb_10_8.write(s[4]);
    reg0.write(s[5]);
    reg1.write(s[6]);
    reg2.write(s[7]);
    reg3.write(s[8]);
    cr.write(s[9]);
    next_addr.write(s[10]);
    execute_en.write(s[11]);
    reg_src0_data.write(s[12]);
    reg_src1_data.write(s[13]);
    imm_data.write(s[14]);
    imm_data_vld.write(s[15]);
    dst_reg.write(s[16]);
    dst_addr.write(s[17]);
    exec_ctrl.write(s[18]);
    d_mem_data_in.write(s[19]);
  }

  void record(std::size_t index) {
    outs[index][0] = cr_update.read();
    outs[index][1] = cr_update_en.read();
    outs[index][2] = reg_wr_data.read();
    outs[index][3] = reg_wr_sel.read();
    outs[index][4] = reg_wr_en.read();
    outs[index][5] = d_mem_addr.read();
    outs[index][6] = d_mem_data_out.read();
    outs[index][7] = d_mem_en.read();
    outs[index][8] = d_mem_rd.read();
    outs[index][9] = d_mem_wr.read();
    outs[index][10] = pc_branch.read();
    outs[index][11] = ret_addr.read();
    outs[index][12] = ret_addr_en.read();
    outs[index][13] = status_reg.read();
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

    std::cout << "[sc] noobs_cpu_execute M_P: " << failures << " failure(s)\n";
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
    for (int cyc = 0; cyc < kNumCycles; ++cyc) {
      Request rq;
      rq.reset_ = stim[static_cast<std::size_t>(cyc)][0];
      rq.cycle_counter = stim[static_cast<std::size_t>(cyc)][1];
      rq.print_en = stim[static_cast<std::size_t>(cyc)][2];
      rq.latch_ret_addr = stim[static_cast<std::size_t>(cyc)][3];
      rq.sp_msb_10_8 = stim[static_cast<std::size_t>(cyc)][4];
      rq.reg0 = stim[static_cast<std::size_t>(cyc)][5];
      rq.reg1 = stim[static_cast<std::size_t>(cyc)][6];
      rq.reg2 = stim[static_cast<std::size_t>(cyc)][7];
      rq.reg3 = stim[static_cast<std::size_t>(cyc)][8];
      rq.cr = stim[static_cast<std::size_t>(cyc)][9];
      rq.next_addr = stim[static_cast<std::size_t>(cyc)][10];
      rq.execute_en = stim[static_cast<std::size_t>(cyc)][11];
      rq.reg_src0_data = stim[static_cast<std::size_t>(cyc)][12];
      rq.reg_src1_data = stim[static_cast<std::size_t>(cyc)][13];
      rq.imm_data = stim[static_cast<std::size_t>(cyc)][14];
      rq.imm_data_vld = stim[static_cast<std::size_t>(cyc)][15];
      rq.dst_reg = stim[static_cast<std::size_t>(cyc)][16];
      rq.dst_addr = stim[static_cast<std::size_t>(cyc)][17];
      rq.exec_ctrl = stim[static_cast<std::size_t>(cyc)][18];
      rq.d_mem_data_in = stim[static_cast<std::size_t>(cyc)][19];
      const Response want = ExecuteContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(cyc)][0] == want.cr_update,
             "M_A/M_P cr_update mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][0]) + " m_a=" + hex(want.cr_update));
      expect(outs[static_cast<std::size_t>(cyc)][1] == want.cr_update_en,
             "M_A/M_P cr_update_en mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][1]) + " m_a=" + hex(want.cr_update_en));
      expect(outs[static_cast<std::size_t>(cyc)][2] == want.reg_wr_data,
             "M_A/M_P reg_wr_data mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][2]) + " m_a=" + hex(want.reg_wr_data));
      expect(outs[static_cast<std::size_t>(cyc)][3] == want.reg_wr_sel,
             "M_A/M_P reg_wr_sel mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][3]) + " m_a=" + hex(want.reg_wr_sel));
      expect(outs[static_cast<std::size_t>(cyc)][4] == want.reg_wr_en,
             "M_A/M_P reg_wr_en mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][4]) + " m_a=" + hex(want.reg_wr_en));
      expect(outs[static_cast<std::size_t>(cyc)][5] == want.d_mem_addr,
             "M_A/M_P d_mem_addr mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][5]) + " m_a=" + hex(want.d_mem_addr));
      expect(outs[static_cast<std::size_t>(cyc)][6] == want.d_mem_data_out,
             "M_A/M_P d_mem_data_out mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][6]) + " m_a=" + hex(want.d_mem_data_out));
      expect(outs[static_cast<std::size_t>(cyc)][7] == want.d_mem_en,
             "M_A/M_P d_mem_en mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][7]) + " m_a=" + hex(want.d_mem_en));
      expect(outs[static_cast<std::size_t>(cyc)][8] == want.d_mem_rd,
             "M_A/M_P d_mem_rd mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][8]) + " m_a=" + hex(want.d_mem_rd));
      expect(outs[static_cast<std::size_t>(cyc)][9] == want.d_mem_wr,
             "M_A/M_P d_mem_wr mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][9]) + " m_a=" + hex(want.d_mem_wr));
      expect(outs[static_cast<std::size_t>(cyc)][10] == want.pc_branch,
             "M_A/M_P pc_branch mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][10]) + " m_a=" + hex(want.pc_branch));
      expect(outs[static_cast<std::size_t>(cyc)][11] == want.ret_addr,
             "M_A/M_P ret_addr mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][11]) + " m_a=" + hex(want.ret_addr));
      expect(outs[static_cast<std::size_t>(cyc)][12] == want.ret_addr_en,
             "M_A/M_P ret_addr_en mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][12]) + " m_a=" + hex(want.ret_addr_en));
      expect(outs[static_cast<std::size_t>(cyc)][13] == want.status_reg,
             "M_A/M_P status_reg mismatch on cycle " + std::to_string(cyc) +
                 " m_p=" + hex(outs[static_cast<std::size_t>(cyc)][13]) + " m_a=" + hex(want.status_reg));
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
      rq.reset_ = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.cycle_counter = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.print_en = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.latch_ret_addr = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.sp_msb_10_8 = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.reg0 = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.reg1 = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.reg2 = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.reg3 = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.cr = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      rq.next_addr = static_cast<std::uint64_t>(i * 5 + 10) & mask_of(kInputWidths[10]);
      rq.execute_en = static_cast<std::uint64_t>(i * 5 + 11) & mask_of(kInputWidths[11]);
      rq.reg_src0_data = static_cast<std::uint64_t>(i * 5 + 12) & mask_of(kInputWidths[12]);
      rq.reg_src1_data = static_cast<std::uint64_t>(i * 5 + 13) & mask_of(kInputWidths[13]);
      rq.imm_data = static_cast<std::uint64_t>(i * 5 + 14) & mask_of(kInputWidths[14]);
      rq.imm_data_vld = static_cast<std::uint64_t>(i * 5 + 15) & mask_of(kInputWidths[15]);
      rq.dst_reg = static_cast<std::uint64_t>(i * 5 + 16) & mask_of(kInputWidths[16]);
      rq.dst_addr = static_cast<std::uint64_t>(i * 5 + 17) & mask_of(kInputWidths[17]);
      rq.exec_ctrl = static_cast<std::uint64_t>(i * 5 + 18) & mask_of(kInputWidths[18]);
      rq.d_mem_data_in = static_cast<std::uint64_t>(i * 5 + 19) & mask_of(kInputWidths[19]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = ExecuteContractView<>::apply(ref, rq);
      expect(got.cr_update == want.cr_update && got.cr_update_en == want.cr_update_en && got.reg_wr_data == want.reg_wr_data && got.reg_wr_sel == want.reg_wr_sel && got.reg_wr_en == want.reg_wr_en && got.d_mem_addr == want.d_mem_addr && got.d_mem_data_out == want.d_mem_data_out && got.d_mem_en == want.d_mem_en && got.d_mem_rd == want.d_mem_rd && got.d_mem_wr == want.d_mem_wr && got.pc_branch == want.pc_branch && got.ret_addr == want.ret_addr && got.ret_addr_en == want.ret_addr_en && got.status_reg == want.status_reg, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] noobs_cpu_execute M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> reset_{"reset_"};
  sc_core::sc_signal<std::uint64_t> cycle_counter{"cycle_counter"};
  sc_core::sc_signal<std::uint64_t> print_en{"print_en"};
  sc_core::sc_signal<std::uint64_t> latch_ret_addr{"latch_ret_addr"};
  sc_core::sc_signal<std::uint64_t> sp_msb_10_8{"sp_msb_10_8"};
  sc_core::sc_signal<std::uint64_t> reg0{"reg0"};
  sc_core::sc_signal<std::uint64_t> reg1{"reg1"};
  sc_core::sc_signal<std::uint64_t> reg2{"reg2"};
  sc_core::sc_signal<std::uint64_t> reg3{"reg3"};
  sc_core::sc_signal<std::uint64_t> cr{"cr"};
  sc_core::sc_signal<std::uint64_t> next_addr{"next_addr"};
  sc_core::sc_signal<std::uint64_t> execute_en{"execute_en"};
  sc_core::sc_signal<std::uint64_t> reg_src0_data{"reg_src0_data"};
  sc_core::sc_signal<std::uint64_t> reg_src1_data{"reg_src1_data"};
  sc_core::sc_signal<std::uint64_t> imm_data{"imm_data"};
  sc_core::sc_signal<std::uint64_t> imm_data_vld{"imm_data_vld"};
  sc_core::sc_signal<std::uint64_t> dst_reg{"dst_reg"};
  sc_core::sc_signal<std::uint64_t> dst_addr{"dst_addr"};
  sc_core::sc_signal<std::uint64_t> exec_ctrl{"exec_ctrl"};
  sc_core::sc_signal<std::uint64_t> d_mem_data_in{"d_mem_data_in"};
  sc_core::sc_signal<std::uint64_t> cr_update{"cr_update"};
  sc_core::sc_signal<std::uint64_t> cr_update_en{"cr_update_en"};
  sc_core::sc_signal<std::uint64_t> reg_wr_data{"reg_wr_data"};
  sc_core::sc_signal<std::uint64_t> reg_wr_sel{"reg_wr_sel"};
  sc_core::sc_signal<std::uint64_t> reg_wr_en{"reg_wr_en"};
  sc_core::sc_signal<std::uint64_t> d_mem_addr{"d_mem_addr"};
  sc_core::sc_signal<std::uint64_t> d_mem_data_out{"d_mem_data_out"};
  sc_core::sc_signal<std::uint64_t> d_mem_en{"d_mem_en"};
  sc_core::sc_signal<std::uint64_t> d_mem_rd{"d_mem_rd"};
  sc_core::sc_signal<std::uint64_t> d_mem_wr{"d_mem_wr"};
  sc_core::sc_signal<std::uint64_t> pc_branch{"pc_branch"};
  sc_core::sc_signal<std::uint64_t> ret_addr{"ret_addr"};
  sc_core::sc_signal<std::uint64_t> ret_addr_en{"ret_addr_en"};
  sc_core::sc_signal<std::uint64_t> status_reg{"status_reg"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ExecuteCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset_(reset_);
  dut.cycle_counter(cycle_counter);
  dut.print_en(print_en);
  dut.latch_ret_addr(latch_ret_addr);
  dut.sp_msb_10_8(sp_msb_10_8);
  dut.reg0(reg0);
  dut.reg1(reg1);
  dut.reg2(reg2);
  dut.reg3(reg3);
  dut.cr(cr);
  dut.next_addr(next_addr);
  dut.execute_en(execute_en);
  dut.reg_src0_data(reg_src0_data);
  dut.reg_src1_data(reg_src1_data);
  dut.imm_data(imm_data);
  dut.imm_data_vld(imm_data_vld);
  dut.dst_reg(dst_reg);
  dut.dst_addr(dst_addr);
  dut.exec_ctrl(exec_ctrl);
  dut.d_mem_data_in(d_mem_data_in);
  dut.cr_update(cr_update);
  dut.cr_update_en(cr_update_en);
  dut.reg_wr_data(reg_wr_data);
  dut.reg_wr_sel(reg_wr_sel);
  dut.reg_wr_en(reg_wr_en);
  dut.d_mem_addr(d_mem_addr);
  dut.d_mem_data_out(d_mem_data_out);
  dut.d_mem_en(d_mem_en);
  dut.d_mem_rd(d_mem_rd);
  dut.d_mem_wr(d_mem_wr);
  dut.pc_branch(pc_branch);
  dut.ret_addr(ret_addr);
  dut.ret_addr_en(ret_addr_en);
  dut.status_reg(status_reg);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset_(reset_);
  driver.cycle_counter(cycle_counter);
  driver.print_en(print_en);
  driver.latch_ret_addr(latch_ret_addr);
  driver.sp_msb_10_8(sp_msb_10_8);
  driver.reg0(reg0);
  driver.reg1(reg1);
  driver.reg2(reg2);
  driver.reg3(reg3);
  driver.cr(cr);
  driver.next_addr(next_addr);
  driver.execute_en(execute_en);
  driver.reg_src0_data(reg_src0_data);
  driver.reg_src1_data(reg_src1_data);
  driver.imm_data(imm_data);
  driver.imm_data_vld(imm_data_vld);
  driver.dst_reg(dst_reg);
  driver.dst_addr(dst_addr);
  driver.exec_ctrl(exec_ctrl);
  driver.d_mem_data_in(d_mem_data_in);
  driver.cr_update(cr_update);
  driver.cr_update_en(cr_update_en);
  driver.reg_wr_data(reg_wr_data);
  driver.reg_wr_sel(reg_wr_sel);
  driver.reg_wr_en(reg_wr_en);
  driver.d_mem_addr(d_mem_addr);
  driver.d_mem_data_out(d_mem_data_out);
  driver.d_mem_en(d_mem_en);
  driver.d_mem_rd(d_mem_rd);
  driver.d_mem_wr(d_mem_wr);
  driver.pc_branch(pc_branch);
  driver.ret_addr(ret_addr);
  driver.ret_addr_en(ret_addr_en);
  driver.status_reg(status_reg);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
ExecuteArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] NOOBS_CPU_EXECUTE PAIR PASS\n"
                              : "[sc] NOOBS_CPU_EXECUTE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
