// SPDX-License-Identifier: MIT

// Testbench for the edma_dp companion pair.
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

#include "edma_dp_arch.h"
#include "edma_dp_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::edma_dp::Params;
using cbb_sc::edma_dp::EdmaDpArch;
using cbb_sc::edma_dp::EdmaDpContractView;
using cbb_sc::edma_dp::EdmaDpCycle;
using cbb_sc::edma_dp::Request;
using cbb_sc::edma_dp::Response;
using cbb_sc::edma_dp::State;
using cbb_sc::edma_dp::EdmaDpContractView;

namespace {
constexpr int kNumCycles = 24;
constexpr int kNumInputs = 14;
constexpr int kInputWidths[kNumInputs] = {1, 1, 1, 2, 5, 32, 32, 16, Params::kAw, Params::kAw, 1, 64, Params::kPwHigh, 1};
constexpr int kNumOutputs = 7;
constexpr int kOutputWidths[kNumOutputs] = {32, Params::kAw, Params::kAw, 1, 1, 64, Params::kPwHigh};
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
  const std::uint64_t m3 = mask_of(2);
  const std::uint64_t m4 = mask_of(5);
  const std::uint64_t m5 = mask_of(32);
  const std::uint64_t m6 = mask_of(32);
  const std::uint64_t m7 = mask_of(16);
  const std::uint64_t m8 = mask_of(Params::kAw);
  const std::uint64_t m9 = mask_of(Params::kAw);
  const std::uint64_t m10 = mask_of(1);
  const std::uint64_t m11 = mask_of(64);
  const std::uint64_t m12 = mask_of(Params::kPwHigh);
  const std::uint64_t m13 = mask_of(1);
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
    s[13] = 0x0ull & m13;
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
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20000000100FDull & m11;
    s[12] = 0x30000ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x10001ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20000000100FDull & m11;
    s[12] = 0x30000ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x20002ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20100000101FDull & m11;
    s[12] = 0x30100ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x20002ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20100000101FDull & m11;
    s[12] = 0x30100ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x30003ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20200000102FDull & m11;
    s[12] = 0x30200ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x30003ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20200000102FDull & m11;
    s[12] = 0x30200ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x40004ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20300000103FDull & m11;
    s[12] = 0x30300ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x40004ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20300000103FDull & m11;
    s[12] = 0x30300ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x50005ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20400000104FDull & m11;
    s[12] = 0x30400ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x50005ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20400000104FDull & m11;
    s[12] = 0x30400ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x60006ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20500000105FDull & m11;
    s[12] = 0x30500ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x5ull & m4;
    s[5] = 0x60006ull & m5;
    s[6] = 0x10ull & m6;
    s[7] = 0x20ull & m7;
    s[8] = 0x30ull & m8;
    s[9] = 0x40ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x20500000105FDull & m11;
    s[12] = 0x30500ull & m12;
    s[13] = 0x0ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1002ull & m11;
    s[12] = 0x2000ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1002ull & m11;
    s[12] = 0x2000ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1102ull & m11;
    s[12] = 0x2100ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1102ull & m11;
    s[12] = 0x2100ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1202ull & m11;
    s[12] = 0x2200ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1202ull & m11;
    s[12] = 0x2200ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1302ull & m11;
    s[12] = 0x2300ull & m12;
    s[13] = 0x1ull & m13;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x50002ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    s[10] = 0x1ull & m10;
    s[11] = 0x1302ull & m11;
    s[12] = 0x2300ull & m12;
    s[13] = 0x1ull & m13;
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
  sc_core::sc_out<std::uint64_t> master_active{"master_active"};
  sc_core::sc_out<std::uint64_t> update2d{"update2d"};
  sc_core::sc_out<std::uint64_t> datamode{"datamode"};
  sc_core::sc_out<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_out<std::uint64_t> stride_reg{"stride_reg"};
  sc_core::sc_out<std::uint64_t> count_reg{"count_reg"};
  sc_core::sc_out<std::uint64_t> inner_count_reload{"inner_count_reload"};
  sc_core::sc_out<std::uint64_t> srcaddr_reg{"srcaddr_reg"};
  sc_core::sc_out<std::uint64_t> dstaddr_reg{"dstaddr_reg"};
  sc_core::sc_out<std::uint64_t> access_in{"access_in"};
  sc_core::sc_out<std::uint64_t> packet_in_lo{"packet_in_lo"};
  sc_core::sc_out<std::uint64_t> packet_in_hi{"packet_in_hi"};
  sc_core::sc_out<std::uint64_t> wait_in{"wait_in"};
  sc_core::sc_in<std::uint64_t> count{"count"};
  sc_core::sc_in<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_in<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_in<std::uint64_t> wait_out{"wait_out"};
  sc_core::sc_in<std::uint64_t> access_out{"access_out"};
  sc_core::sc_in<std::uint64_t> packet_out_lo{"packet_out_lo"};
  sc_core::sc_in<std::uint64_t> packet_out_hi{"packet_out_hi"};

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
    master_active.write(s[1]);
    update2d.write(s[2]);
    datamode.write(s[3]);
    ctrlmode.write(s[4]);
    stride_reg.write(s[5]);
    count_reg.write(s[6]);
    inner_count_reload.write(s[7]);
    srcaddr_reg.write(s[8]);
    dstaddr_reg.write(s[9]);
    access_in.write(s[10]);
    packet_in_lo.write(s[11]);
    packet_in_hi.write(s[12]);
    wait_in.write(s[13]);
  }

  void record(std::size_t index) {
    outs[index][0] = count.read();
    outs[index][1] = srcaddr.read();
    outs[index][2] = dstaddr.read();
    outs[index][3] = wait_out.read();
    outs[index][4] = access_out.read();
    outs[index][5] = packet_out_lo.read();
    outs[index][6] = packet_out_hi.read();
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

    std::cout << "[sc] edma_dp M_P: " << failures << " failure(s)\n";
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
      rq.master_active = stim[static_cast<std::size_t>(n)][1];
      rq.update2d = stim[static_cast<std::size_t>(n)][2];
      rq.datamode = stim[static_cast<std::size_t>(n)][3];
      rq.ctrlmode = stim[static_cast<std::size_t>(n)][4];
      rq.stride_reg = stim[static_cast<std::size_t>(n)][5];
      rq.count_reg = stim[static_cast<std::size_t>(n)][6];
      rq.inner_count_reload = stim[static_cast<std::size_t>(n)][7];
      rq.srcaddr_reg = stim[static_cast<std::size_t>(n)][8];
      rq.dstaddr_reg = stim[static_cast<std::size_t>(n)][9];
      rq.access_in = stim[static_cast<std::size_t>(n)][10];
      rq.packet_in_lo = stim[static_cast<std::size_t>(n)][11];
      rq.packet_in_hi = stim[static_cast<std::size_t>(n)][12];
      rq.wait_in = stim[static_cast<std::size_t>(n)][13];
      const Response want = EdmaDpContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.count && outs[static_cast<std::size_t>(n)][1] == want.srcaddr && outs[static_cast<std::size_t>(n)][2] == want.dstaddr && outs[static_cast<std::size_t>(n)][3] == want.wait_out && outs[static_cast<std::size_t>(n)][4] == want.access_out && outs[static_cast<std::size_t>(n)][5] == want.packet_out_lo && outs[static_cast<std::size_t>(n)][6] == want.packet_out_hi,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.count));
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
      rq.master_active = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.update2d = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.datamode = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.ctrlmode = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.stride_reg = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.count_reg = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.inner_count_reload = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.srcaddr_reg = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.dstaddr_reg = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      rq.access_in = static_cast<std::uint64_t>(i * 5 + 10) & mask_of(kInputWidths[10]);
      rq.packet_in_lo = static_cast<std::uint64_t>(i * 5 + 11) & mask_of(kInputWidths[11]);
      rq.packet_in_hi = static_cast<std::uint64_t>(i * 5 + 12) & mask_of(kInputWidths[12]);
      rq.wait_in = static_cast<std::uint64_t>(i * 5 + 13) & mask_of(kInputWidths[13]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = EdmaDpContractView<>::apply(ref, rq);
      expect(got.count == want.count && got.srcaddr == want.srcaddr && got.dstaddr == want.dstaddr && got.wait_out == want.wait_out && got.access_out == want.access_out && got.packet_out_lo == want.packet_out_lo && got.packet_out_hi == want.packet_out_hi, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] edma_dp M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> master_active{"master_active"};
  sc_core::sc_signal<std::uint64_t> update2d{"update2d"};
  sc_core::sc_signal<std::uint64_t> datamode{"datamode"};
  sc_core::sc_signal<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_signal<std::uint64_t> stride_reg{"stride_reg"};
  sc_core::sc_signal<std::uint64_t> count_reg{"count_reg"};
  sc_core::sc_signal<std::uint64_t> inner_count_reload{"inner_count_reload"};
  sc_core::sc_signal<std::uint64_t> srcaddr_reg{"srcaddr_reg"};
  sc_core::sc_signal<std::uint64_t> dstaddr_reg{"dstaddr_reg"};
  sc_core::sc_signal<std::uint64_t> access_in{"access_in"};
  sc_core::sc_signal<std::uint64_t> packet_in_lo{"packet_in_lo"};
  sc_core::sc_signal<std::uint64_t> packet_in_hi{"packet_in_hi"};
  sc_core::sc_signal<std::uint64_t> wait_in{"wait_in"};
  sc_core::sc_signal<std::uint64_t> count{"count"};
  sc_core::sc_signal<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_signal<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_signal<std::uint64_t> wait_out{"wait_out"};
  sc_core::sc_signal<std::uint64_t> access_out{"access_out"};
  sc_core::sc_signal<std::uint64_t> packet_out_lo{"packet_out_lo"};
  sc_core::sc_signal<std::uint64_t> packet_out_hi{"packet_out_hi"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EdmaDpCycle<> dut{"dut"};
  dut.clk(clk);
  dut.nreset(nreset);
  dut.master_active(master_active);
  dut.update2d(update2d);
  dut.datamode(datamode);
  dut.ctrlmode(ctrlmode);
  dut.stride_reg(stride_reg);
  dut.count_reg(count_reg);
  dut.inner_count_reload(inner_count_reload);
  dut.srcaddr_reg(srcaddr_reg);
  dut.dstaddr_reg(dstaddr_reg);
  dut.access_in(access_in);
  dut.packet_in_lo(packet_in_lo);
  dut.packet_in_hi(packet_in_hi);
  dut.wait_in(wait_in);
  dut.count(count);
  dut.srcaddr(srcaddr);
  dut.dstaddr(dstaddr);
  dut.wait_out(wait_out);
  dut.access_out(access_out);
  dut.packet_out_lo(packet_out_lo);
  dut.packet_out_hi(packet_out_hi);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.nreset(nreset);
  driver.master_active(master_active);
  driver.update2d(update2d);
  driver.datamode(datamode);
  driver.ctrlmode(ctrlmode);
  driver.stride_reg(stride_reg);
  driver.count_reg(count_reg);
  driver.inner_count_reload(inner_count_reload);
  driver.srcaddr_reg(srcaddr_reg);
  driver.dstaddr_reg(dstaddr_reg);
  driver.access_in(access_in);
  driver.packet_in_lo(packet_in_lo);
  driver.packet_in_hi(packet_in_hi);
  driver.wait_in(wait_in);
  driver.count(count);
  driver.srcaddr(srcaddr);
  driver.dstaddr(dstaddr);
  driver.wait_out(wait_out);
  driver.access_out(access_out);
  driver.packet_out_lo(packet_out_lo);
  driver.packet_out_hi(packet_out_hi);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
EdmaDpArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] EDMA_DP PAIR PASS\n"
                              : "[sc] EDMA_DP PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
