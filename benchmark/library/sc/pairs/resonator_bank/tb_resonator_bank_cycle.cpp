// SPDX-License-Identifier: MIT

// Testbench for the resonator_bank companion pair.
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

#include "resonator_bank_arch.h"
#include "resonator_bank_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::resonator_bank::Params;
using cbb_sc::resonator_bank::ResonatorBankArch;
using cbb_sc::resonator_bank::ResonatorBankContractView;
using cbb_sc::resonator_bank::ResonatorBankCycle;
using cbb_sc::resonator_bank::Request;
using cbb_sc::resonator_bank::Response;
using cbb_sc::resonator_bank::State;
using cbb_sc::resonator_bank::ResonatorBankContractView;

namespace {
constexpr int kNumCycles = 70;
constexpr int kNumInputs = 6;
constexpr int kInputWidths[kNumInputs] = {1, 1, Params::kWidth, 16, 8, 16};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {3, Params::kWidth};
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
  const std::uint64_t m2 = mask_of(Params::kWidth);
  const std::uint64_t m3 = mask_of(16);
  const std::uint64_t m4 = mask_of(8);
  const std::uint64_t m5 = mask_of(16);
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x25ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xBull & m4;
    s[5] = 0x5ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x4Aull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x16ull & m4;
    s[5] = 0xAull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x6Full & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x21ull & m4;
    s[5] = 0xFull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x94ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2Cull & m4;
    s[5] = 0x14ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xB9ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x37ull & m4;
    s[5] = 0x19ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xDEull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x42ull & m4;
    s[5] = 0x1Eull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x103ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x4Dull & m4;
    s[5] = 0x23ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x128ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x58ull & m4;
    s[5] = 0x28ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x14Dull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x63ull & m4;
    s[5] = 0x2Dull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x172ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x6Eull & m4;
    s[5] = 0x32ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x197ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x79ull & m4;
    s[5] = 0x37ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1BCull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x84ull & m4;
    s[5] = 0x3Cull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1E1ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x8Full & m4;
    s[5] = 0x41ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x206ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x9Aull & m4;
    s[5] = 0x46ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x22Bull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xA5ull & m4;
    s[5] = 0x4Bull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x250ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xB0ull & m4;
    s[5] = 0x50ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x275ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xBBull & m4;
    s[5] = 0x55ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x29Aull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xC6ull & m4;
    s[5] = 0x5Aull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2BFull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xD1ull & m4;
    s[5] = 0x5Full & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2E4ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xDCull & m4;
    s[5] = 0x64ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x309ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xE7ull & m4;
    s[5] = 0x69ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x32Eull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xF2ull & m4;
    s[5] = 0x6Eull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x353ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0xFDull & m4;
    s[5] = 0x73ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x378ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x108ull & m4;
    s[5] = 0x78ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x39Dull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x113ull & m4;
    s[5] = 0x7Dull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3C2ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x11Eull & m4;
    s[5] = 0x82ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3E7ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x129ull & m4;
    s[5] = 0x87ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x40Cull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x134ull & m4;
    s[5] = 0x8Cull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x431ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x13Full & m4;
    s[5] = 0x91ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x456ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x14Aull & m4;
    s[5] = 0x96ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x47Bull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x155ull & m4;
    s[5] = 0x9Bull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x4A0ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x160ull & m4;
    s[5] = 0xA0ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x4C5ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x16Bull & m4;
    s[5] = 0xA5ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x4EAull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x176ull & m4;
    s[5] = 0xAAull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x50Full & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x181ull & m4;
    s[5] = 0xAFull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x534ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x18Cull & m4;
    s[5] = 0xB4ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x559ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x197ull & m4;
    s[5] = 0xB9ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x57Eull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1A2ull & m4;
    s[5] = 0xBEull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x5A3ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1ADull & m4;
    s[5] = 0xC3ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x5C8ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1B8ull & m4;
    s[5] = 0xC8ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x5EDull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1C3ull & m4;
    s[5] = 0xCDull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x612ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1CEull & m4;
    s[5] = 0xD2ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x637ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1D9ull & m4;
    s[5] = 0xD7ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x65Cull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1E4ull & m4;
    s[5] = 0xDCull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x681ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1EFull & m4;
    s[5] = 0xE1ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x6A6ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x1FAull & m4;
    s[5] = 0xE6ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x6CBull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x205ull & m4;
    s[5] = 0xEBull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x6F0ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x210ull & m4;
    s[5] = 0xF0ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x715ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x21Bull & m4;
    s[5] = 0xF5ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x73Aull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x226ull & m4;
    s[5] = 0xFAull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x75Full & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x231ull & m4;
    s[5] = 0xFFull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x784ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x23Cull & m4;
    s[5] = 0x4ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x7A9ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x247ull & m4;
    s[5] = 0x9ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x7CEull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x252ull & m4;
    s[5] = 0xEull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x7F3ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x25Dull & m4;
    s[5] = 0x13ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x818ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x268ull & m4;
    s[5] = 0x18ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x83Dull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x273ull & m4;
    s[5] = 0x1Dull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x862ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x27Eull & m4;
    s[5] = 0x22ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x887ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x289ull & m4;
    s[5] = 0x27ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x8ACull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x294ull & m4;
    s[5] = 0x2Cull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x8D1ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x29Full & m4;
    s[5] = 0x31ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x8F6ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2AAull & m4;
    s[5] = 0x36ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x91Bull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2B5ull & m4;
    s[5] = 0x3Bull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x940ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2C0ull & m4;
    s[5] = 0x40ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x965ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2CBull & m4;
    s[5] = 0x45ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x98Aull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2D6ull & m4;
    s[5] = 0x4Aull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x9AFull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2E1ull & m4;
    s[5] = 0x4Full & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x9D4ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2ECull & m4;
    s[5] = 0x54ull & m5;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x9F9ull & m2;
    s[3] = 0x12Cull & m3;
    s[4] = 0x2F7ull & m4;
    s[5] = 0x59ull & m5;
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
  sc_core::sc_out<std::uint64_t> rst{"rst"};
  sc_core::sc_out<std::uint64_t> calibrate{"calibrate"};
  sc_core::sc_out<std::uint64_t> audio_in{"audio_in"};
  sc_core::sc_out<std::uint64_t> base_freq{"base_freq"};
  sc_core::sc_out<std::uint64_t> q_factor{"q_factor"};
  sc_core::sc_out<std::uint64_t> mod_signal{"mod_signal"};
  sc_core::sc_in<std::uint64_t> cal_done_flags{"cal_done_flags"};
  sc_core::sc_in<std::uint64_t> audio_out{"audio_out"};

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
    rst.write(s[0]);
    calibrate.write(s[1]);
    audio_in.write(s[2]);
    base_freq.write(s[3]);
    q_factor.write(s[4]);
    mod_signal.write(s[5]);
  }

  void record(std::size_t index) {
    outs[index][0] = cal_done_flags.read();
    outs[index][1] = audio_out.read();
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

    std::cout << "[sc] resonator_bank M_P: " << failures << " failure(s)\n";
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
      rq.rst = stim[static_cast<std::size_t>(n)][0];
      rq.calibrate = stim[static_cast<std::size_t>(n)][1];
      rq.audio_in = stim[static_cast<std::size_t>(n)][2];
      rq.base_freq = stim[static_cast<std::size_t>(n)][3];
      rq.q_factor = stim[static_cast<std::size_t>(n)][4];
      rq.mod_signal = stim[static_cast<std::size_t>(n)][5];
      const Response want = ResonatorBankContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.cal_done_flags && outs[static_cast<std::size_t>(n)][1] == want.audio_out,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.cal_done_flags));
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
      rq.rst = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.calibrate = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.audio_in = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.base_freq = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.q_factor = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.mod_signal = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = ResonatorBankContractView<>::apply(ref, rq);
      expect(got.cal_done_flags == want.cal_done_flags && got.audio_out == want.audio_out, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] resonator_bank M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> rst{"rst"};
  sc_core::sc_signal<std::uint64_t> calibrate{"calibrate"};
  sc_core::sc_signal<std::uint64_t> audio_in{"audio_in"};
  sc_core::sc_signal<std::uint64_t> base_freq{"base_freq"};
  sc_core::sc_signal<std::uint64_t> q_factor{"q_factor"};
  sc_core::sc_signal<std::uint64_t> mod_signal{"mod_signal"};
  sc_core::sc_signal<std::uint64_t> cal_done_flags{"cal_done_flags"};
  sc_core::sc_signal<std::uint64_t> audio_out{"audio_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ResonatorBankCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.calibrate(calibrate);
  dut.audio_in(audio_in);
  dut.base_freq(base_freq);
  dut.q_factor(q_factor);
  dut.mod_signal(mod_signal);
  dut.cal_done_flags(cal_done_flags);
  dut.audio_out(audio_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.calibrate(calibrate);
  driver.audio_in(audio_in);
  driver.base_freq(base_freq);
  driver.q_factor(q_factor);
  driver.mod_signal(mod_signal);
  driver.cal_done_flags(cal_done_flags);
  driver.audio_out(audio_out);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
ResonatorBankArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RESONATOR_BANK PAIR PASS\n"
                              : "[sc] RESONATOR_BANK PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
