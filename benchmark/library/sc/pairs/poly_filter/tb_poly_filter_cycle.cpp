// SPDX-License-Identifier: MIT

// Testbench for the poly_filter companion pair.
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

#include "poly_filter_arch.h"
#include "poly_filter_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::poly_filter::Params;
using cbb_sc::poly_filter::PolyFilterArch;
using cbb_sc::poly_filter::PolyFilterContractView;
using cbb_sc::poly_filter::PolyFilterCycle;
using cbb_sc::poly_filter::Request;
using cbb_sc::poly_filter::Response;
using cbb_sc::poly_filter::State;
using cbb_sc::poly_filter::PolyFilterContractView;

namespace {
constexpr int kNumCycles = 60;
constexpr int kNumInputs = 11;
constexpr int kInputWidths[kNumInputs] = {1, 1, Params::kPhaseWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kAccWidth, 1};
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
  const std::uint64_t m2 = mask_of(Params::kPhaseWidth);
  const std::uint64_t m3 = mask_of(Params::kDataWidth);
  const std::uint64_t m4 = mask_of(Params::kDataWidth);
  const std::uint64_t m5 = mask_of(Params::kDataWidth);
  const std::uint64_t m6 = mask_of(Params::kDataWidth);
  const std::uint64_t m7 = mask_of(Params::kDataWidth);
  const std::uint64_t m8 = mask_of(Params::kDataWidth);
  const std::uint64_t m9 = mask_of(Params::kDataWidth);
  const std::uint64_t m10 = mask_of(Params::kDataWidth);
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x649ull & m3;
    s[4] = 0xF06Cull & m4;
    s[5] = 0x398Cull & m5;
    s[6] = 0xC921ull & m6;
    s[7] = 0x481Eull & m7;
    s[8] = 0x1627ull & m8;
    s[9] = 0x4702ull & m9;
    s[10] = 0x3992ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x76AEull & m3;
    s[4] = 0x4778ull & m4;
    s[5] = 0x4B78ull & m5;
    s[6] = 0x10F4ull & m6;
    s[7] = 0x1F09ull & m7;
    s[8] = 0x45EDull & m8;
    s[9] = 0x765Bull & m9;
    s[10] = 0xE53Full & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0xD33Cull & m3;
    s[4] = 0x68ECull & m4;
    s[5] = 0x2FACull & m5;
    s[6] = 0x3C7Dull & m6;
    s[7] = 0xA6Dull & m7;
    s[8] = 0xCE4Eull & m8;
    s[9] = 0xAEDDull & m9;
    s[10] = 0x65A1ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x696Full & m3;
    s[4] = 0xA91Eull & m4;
    s[5] = 0xC8ACull & m5;
    s[6] = 0xBAD3ull & m6;
    s[7] = 0x7E3Dull & m7;
    s[8] = 0x6BB0ull & m8;
    s[9] = 0x6F10ull & m9;
    s[10] = 0xD52Aull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1EBFull & m3;
    s[4] = 0x1A66ull & m4;
    s[5] = 0x5C1Aull & m5;
    s[6] = 0xB604ull & m6;
    s[7] = 0x44FCull & m7;
    s[8] = 0x6860ull & m8;
    s[9] = 0x4B95ull & m9;
    s[10] = 0xC0B9ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0xF8Cull & m3;
    s[4] = 0x2C16ull & m4;
    s[5] = 0xE09Aull & m5;
    s[6] = 0x6FCCull & m6;
    s[7] = 0x6A5Cull & m7;
    s[8] = 0xDD62ull & m8;
    s[9] = 0xBC25ull & m9;
    s[10] = 0x633Bull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0xA94Aull & m3;
    s[4] = 0x7038ull & m4;
    s[5] = 0xF6D5ull & m5;
    s[6] = 0x1534ull & m6;
    s[7] = 0x86DBull & m7;
    s[8] = 0xAC09ull & m8;
    s[9] = 0x9635ull & m9;
    s[10] = 0xAB2Eull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xCAD6ull & m3;
    s[4] = 0xF6B1ull & m4;
    s[5] = 0xA1FCull & m5;
    s[6] = 0x6D22ull & m6;
    s[7] = 0x30CCull & m7;
    s[8] = 0x9CD5ull & m8;
    s[9] = 0x5A43ull & m9;
    s[10] = 0x9714ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x2FE2ull & m3;
    s[4] = 0x58DFull & m4;
    s[5] = 0x62B5ull & m5;
    s[6] = 0xEB9ull & m6;
    s[7] = 0xBFDCull & m7;
    s[8] = 0x30F8ull & m8;
    s[9] = 0xCC60ull & m9;
    s[10] = 0x91D3ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x9C74ull & m3;
    s[4] = 0x64CFull & m4;
    s[5] = 0x3A5Dull & m5;
    s[6] = 0xE8DBull & m6;
    s[7] = 0x67BBull & m7;
    s[8] = 0xAAF9ull & m8;
    s[9] = 0xE3ACull & m9;
    s[10] = 0xCE4Dull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x18D8ull & m3;
    s[4] = 0x3C6Full & m4;
    s[5] = 0x890Eull & m5;
    s[6] = 0x329Eull & m6;
    s[7] = 0x3D17ull & m7;
    s[8] = 0x6362ull & m8;
    s[9] = 0x66F7ull & m9;
    s[10] = 0xABA1ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x531Full & m3;
    s[4] = 0x4DC2ull & m4;
    s[5] = 0xF38Dull & m5;
    s[6] = 0x1DACull & m6;
    s[7] = 0xFF0Dull & m7;
    s[8] = 0x8E56ull & m8;
    s[9] = 0xBEABull & m9;
    s[10] = 0xFB02ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x137Eull & m3;
    s[4] = 0x395Aull & m4;
    s[5] = 0xF889ull & m5;
    s[6] = 0x469Eull & m6;
    s[7] = 0xFECDull & m7;
    s[8] = 0xC96ull & m8;
    s[9] = 0x826Full & m9;
    s[10] = 0xFAC1ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0xF093ull & m3;
    s[4] = 0xB288ull & m4;
    s[5] = 0x7991ull & m5;
    s[6] = 0x5BAull & m6;
    s[7] = 0x318Cull & m7;
    s[8] = 0xC018ull & m8;
    s[9] = 0x90A6ull & m9;
    s[10] = 0xE445ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x5A2Bull & m3;
    s[4] = 0x1716ull & m4;
    s[5] = 0x43A8ull & m5;
    s[6] = 0x3FECull & m6;
    s[7] = 0x1998ull & m7;
    s[8] = 0x69BBull & m8;
    s[9] = 0x62FAull & m9;
    s[10] = 0x98F2ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x5E1Eull & m3;
    s[4] = 0xE8E2ull & m4;
    s[5] = 0xCD84ull & m5;
    s[6] = 0x7431ull & m6;
    s[7] = 0x63A6ull & m7;
    s[8] = 0xEC4Full & m8;
    s[9] = 0x9DF0ull & m9;
    s[10] = 0xEF0Dull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0xA6E3ull & m3;
    s[4] = 0x446Bull & m4;
    s[5] = 0xBE3Eull & m5;
    s[6] = 0x3F38ull & m6;
    s[7] = 0xB197ull & m7;
    s[8] = 0x6212ull & m8;
    s[9] = 0x95DDull & m9;
    s[10] = 0xC235ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x5514ull & m3;
    s[4] = 0x1582ull & m4;
    s[5] = 0x3CD4ull & m5;
    s[6] = 0xD989ull & m6;
    s[7] = 0x6A52ull & m7;
    s[8] = 0x4800ull & m8;
    s[9] = 0x7DB3ull & m9;
    s[10] = 0xC2EBull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x9D48ull & m3;
    s[4] = 0x68DFull & m4;
    s[5] = 0xD9DDull & m5;
    s[6] = 0x9D2Aull & m6;
    s[7] = 0x7C49ull & m7;
    s[8] = 0x89F5ull & m8;
    s[9] = 0x135Aull & m9;
    s[10] = 0x10E2ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xF1CDull & m3;
    s[4] = 0x8C54ull & m4;
    s[5] = 0x8485ull & m5;
    s[6] = 0x6781ull & m6;
    s[7] = 0xDEA7ull & m7;
    s[8] = 0xBA4Eull & m8;
    s[9] = 0x6BCFull & m9;
    s[10] = 0xCD74ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1117ull & m3;
    s[4] = 0xE31Dull & m4;
    s[5] = 0xC4AFull & m5;
    s[6] = 0x659Aull & m6;
    s[7] = 0x7AE1ull & m7;
    s[8] = 0x6DC3ull & m8;
    s[9] = 0xA4DDull & m9;
    s[10] = 0xB0F4ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x9814ull & m3;
    s[4] = 0xBC8Bull & m4;
    s[5] = 0x3981ull & m5;
    s[6] = 0x6E98ull & m6;
    s[7] = 0x21C5ull & m7;
    s[8] = 0x7F81ull & m8;
    s[9] = 0xF584ull & m9;
    s[10] = 0xFFECull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0xE763ull & m3;
    s[4] = 0x8E01ull & m4;
    s[5] = 0x5CF6ull & m5;
    s[6] = 0xD5E7ull & m6;
    s[7] = 0x1147ull & m7;
    s[8] = 0x22D4ull & m8;
    s[9] = 0xF707ull & m9;
    s[10] = 0x4EDAull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x9823ull & m3;
    s[4] = 0xF293ull & m4;
    s[5] = 0x2DBull & m5;
    s[6] = 0x1Aull & m6;
    s[7] = 0x8DF1ull & m7;
    s[8] = 0xC265ull & m8;
    s[9] = 0x8B82ull & m9;
    s[10] = 0x9189ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x99D5ull & m3;
    s[4] = 0x7DF9ull & m4;
    s[5] = 0x9D6Cull & m5;
    s[6] = 0xCE90ull & m6;
    s[7] = 0x7765ull & m7;
    s[8] = 0x7A63ull & m8;
    s[9] = 0x48EFull & m9;
    s[10] = 0xA3B3ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x3126ull & m3;
    s[4] = 0x600Bull & m4;
    s[5] = 0xA8Eull & m5;
    s[6] = 0xBF14ull & m6;
    s[7] = 0xFC21ull & m7;
    s[8] = 0x9CB3ull & m8;
    s[9] = 0xF01Dull & m9;
    s[10] = 0x84F6ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x9E01ull & m3;
    s[4] = 0xC679ull & m4;
    s[5] = 0xCBC6ull & m5;
    s[6] = 0x6D4Dull & m6;
    s[7] = 0x7178ull & m7;
    s[8] = 0xD247ull & m8;
    s[9] = 0x18B8ull & m9;
    s[10] = 0x7C0Full & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x7A90ull & m3;
    s[4] = 0x18A4ull & m4;
    s[5] = 0xD290ull & m5;
    s[6] = 0xA5BDull & m6;
    s[7] = 0x8BBEull & m7;
    s[8] = 0x3744ull & m8;
    s[9] = 0x1F94ull & m9;
    s[10] = 0xA7D2ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x7F1Full & m3;
    s[4] = 0xFBBFull & m4;
    s[5] = 0xDAEEull & m5;
    s[6] = 0x4808ull & m6;
    s[7] = 0x1867ull & m7;
    s[8] = 0x9E3Aull & m8;
    s[9] = 0xA010ull & m9;
    s[10] = 0x16F1ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0xD15Dull & m3;
    s[4] = 0x7364ull & m4;
    s[5] = 0xE180ull & m5;
    s[6] = 0x4862ull & m6;
    s[7] = 0x273Full & m7;
    s[8] = 0xBDBull & m8;
    s[9] = 0xFCAAull & m9;
    s[10] = 0xF25Aull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0xE14Bull & m3;
    s[4] = 0x8B23ull & m4;
    s[5] = 0xF5C8ull & m5;
    s[6] = 0xF4C3ull & m6;
    s[7] = 0x1BCull & m7;
    s[8] = 0xAD80ull & m8;
    s[9] = 0x7865ull & m9;
    s[10] = 0x5667ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x2DF5ull & m3;
    s[4] = 0xEE30ull & m4;
    s[5] = 0xB7C8ull & m5;
    s[6] = 0x1D20ull & m6;
    s[7] = 0xC8AEull & m7;
    s[8] = 0xA4FEull & m8;
    s[9] = 0xC73Dull & m9;
    s[10] = 0x6785ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0xD602ull & m3;
    s[4] = 0x7024ull & m4;
    s[5] = 0x1DB2ull & m5;
    s[6] = 0xE471ull & m6;
    s[7] = 0x13E2ull & m7;
    s[8] = 0xD303ull & m8;
    s[9] = 0xE6E5ull & m9;
    s[10] = 0xCD8Eull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x4599ull & m3;
    s[4] = 0xA321ull & m4;
    s[5] = 0xDB33ull & m5;
    s[6] = 0x7A93ull & m6;
    s[7] = 0x83E0ull & m7;
    s[8] = 0x2E8Cull & m8;
    s[9] = 0xE83Cull & m9;
    s[10] = 0x1C97ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x4649ull & m3;
    s[4] = 0x9D0Aull & m4;
    s[5] = 0x646Full & m5;
    s[6] = 0x4015ull & m6;
    s[7] = 0xC31Dull & m7;
    s[8] = 0xEFC7ull & m8;
    s[9] = 0x7508ull & m9;
    s[10] = 0x8CC0ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xAE98ull & m3;
    s[4] = 0xAE71ull & m4;
    s[5] = 0xD798ull & m5;
    s[6] = 0xA05Cull & m6;
    s[7] = 0x8B8Cull & m7;
    s[8] = 0xE177ull & m8;
    s[9] = 0xD725ull & m9;
    s[10] = 0xAF63ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x2366ull & m3;
    s[4] = 0x5F5Eull & m4;
    s[5] = 0x73C3ull & m5;
    s[6] = 0x8516ull & m6;
    s[7] = 0x56C0ull & m7;
    s[8] = 0x3B94ull & m8;
    s[9] = 0x3764ull & m9;
    s[10] = 0x9ED7ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x882Full & m3;
    s[4] = 0xE6A2ull & m4;
    s[5] = 0xDD3Cull & m5;
    s[6] = 0x64AEull & m6;
    s[7] = 0x280Bull & m7;
    s[8] = 0x3062ull & m8;
    s[9] = 0xAADAull & m9;
    s[10] = 0xF8D4ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0xF41Bull & m3;
    s[4] = 0xB453ull & m4;
    s[5] = 0x495Aull & m5;
    s[6] = 0xDF47ull & m6;
    s[7] = 0xF6F5ull & m7;
    s[8] = 0x4FC0ull & m8;
    s[9] = 0x1FC0ull & m9;
    s[10] = 0x82DFull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xA49Dull & m3;
    s[4] = 0xA098ull & m4;
    s[5] = 0x9DB4ull & m5;
    s[6] = 0x1E42ull & m6;
    s[7] = 0xA642ull & m7;
    s[8] = 0x3D88ull & m8;
    s[9] = 0x74D9ull & m9;
    s[10] = 0x5B17ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x870Eull & m3;
    s[4] = 0x47CBull & m4;
    s[5] = 0x9BBEull & m5;
    s[6] = 0xC72Aull & m6;
    s[7] = 0xE1FFull & m7;
    s[8] = 0xA2B6ull & m8;
    s[9] = 0x849Aull & m9;
    s[10] = 0x264Eull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x561Full & m3;
    s[4] = 0x4C05ull & m4;
    s[5] = 0x492Eull & m5;
    s[6] = 0xF2FDull & m6;
    s[7] = 0x48DDull & m7;
    s[8] = 0xDA0Dull & m8;
    s[9] = 0xE820ull & m9;
    s[10] = 0x5C60ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x5839ull & m3;
    s[4] = 0xEBC1ull & m4;
    s[5] = 0x443Aull & m5;
    s[6] = 0xB620ull & m6;
    s[7] = 0xC74Aull & m7;
    s[8] = 0xF9D3ull & m8;
    s[9] = 0x6632ull & m9;
    s[10] = 0xF6CFull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xAC0Aull & m3;
    s[4] = 0x6B8ull & m4;
    s[5] = 0xFFFEull & m5;
    s[6] = 0xBE63ull & m6;
    s[7] = 0x602Cull & m7;
    s[8] = 0x45BAull & m8;
    s[9] = 0xF770ull & m9;
    s[10] = 0x9DABull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x52FDull & m3;
    s[4] = 0x6A00ull & m4;
    s[5] = 0x30EDull & m5;
    s[6] = 0xEC23ull & m6;
    s[7] = 0xFE46ull & m7;
    s[8] = 0xB110ull & m8;
    s[9] = 0x44B2ull & m9;
    s[10] = 0x2465ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x9424ull & m3;
    s[4] = 0x5651ull & m4;
    s[5] = 0x214Eull & m5;
    s[6] = 0x3233ull & m6;
    s[7] = 0x9A0ull & m7;
    s[8] = 0x1A61ull & m8;
    s[9] = 0xB20Eull & m9;
    s[10] = 0x5C26ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x79D0ull & m3;
    s[4] = 0x2583ull & m4;
    s[5] = 0xBDB1ull & m5;
    s[6] = 0xD3F8ull & m6;
    s[7] = 0xD491ull & m7;
    s[8] = 0x987Eull & m8;
    s[9] = 0x1A98ull & m9;
    s[10] = 0x986Cull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xCCD4ull & m3;
    s[4] = 0x3254ull & m4;
    s[5] = 0x2156ull & m5;
    s[6] = 0x317Bull & m6;
    s[7] = 0xCED5ull & m7;
    s[8] = 0x53C6ull & m8;
    s[9] = 0x96A8ull & m9;
    s[10] = 0x52DBull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x12A9ull & m3;
    s[4] = 0xB02Cull & m4;
    s[5] = 0x2602ull & m5;
    s[6] = 0x49A2ull & m6;
    s[7] = 0xCA76ull & m7;
    s[8] = 0x933Dull & m8;
    s[9] = 0x33BDull & m9;
    s[10] = 0xA69Eull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x7D7Dull & m3;
    s[4] = 0x7FB4ull & m4;
    s[5] = 0xF1DCull & m5;
    s[6] = 0xB7D2ull & m6;
    s[7] = 0xD37Bull & m7;
    s[8] = 0xDAD4ull & m8;
    s[9] = 0x54CEull & m9;
    s[10] = 0x86B8ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x702ull & m3;
    s[4] = 0x7B62ull & m4;
    s[5] = 0x6DC3ull & m5;
    s[6] = 0x903ull & m6;
    s[7] = 0x4C18ull & m7;
    s[8] = 0x35DEull & m8;
    s[9] = 0x8FC6ull & m9;
    s[10] = 0x6044ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0xFB35ull & m3;
    s[4] = 0x73FCull & m4;
    s[5] = 0xB02Aull & m5;
    s[6] = 0xE9BEull & m6;
    s[7] = 0x522Bull & m7;
    s[8] = 0x9398ull & m8;
    s[9] = 0xEF7Eull & m9;
    s[10] = 0xBB3Eull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x7745ull & m3;
    s[4] = 0x8E0Aull & m4;
    s[5] = 0xB6C3ull & m5;
    s[6] = 0x8859ull & m6;
    s[7] = 0xEE8Full & m7;
    s[8] = 0xAFA5ull & m8;
    s[9] = 0xC009ull & m9;
    s[10] = 0x668Cull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0xDDEDull & m3;
    s[4] = 0xD47Aull & m4;
    s[5] = 0x157Bull & m5;
    s[6] = 0x869ull & m6;
    s[7] = 0xED0Cull & m7;
    s[8] = 0xAC3Eull & m8;
    s[9] = 0xF1B1ull & m9;
    s[10] = 0xD7FDull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x28D7ull & m3;
    s[4] = 0xED34ull & m4;
    s[5] = 0xFB7Bull & m5;
    s[6] = 0xE07ull & m6;
    s[7] = 0x74ull & m7;
    s[8] = 0x7AE7ull & m8;
    s[9] = 0x19F7ull & m9;
    s[10] = 0xC998ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x9045ull & m3;
    s[4] = 0xCB43ull & m4;
    s[5] = 0x8EDAull & m5;
    s[6] = 0x2CC0ull & m6;
    s[7] = 0xE7D1ull & m7;
    s[8] = 0x7D87ull & m8;
    s[9] = 0x514Eull & m9;
    s[10] = 0xE40Full & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x7D10ull & m3;
    s[4] = 0xC890ull & m4;
    s[5] = 0x5F89ull & m5;
    s[6] = 0xFC40ull & m6;
    s[7] = 0x75DEull & m7;
    s[8] = 0x416Dull & m8;
    s[9] = 0x8C65ull & m9;
    s[10] = 0xAF3Cull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1207ull & m3;
    s[4] = 0x8556ull & m4;
    s[5] = 0x8C4Cull & m5;
    s[6] = 0x346Full & m6;
    s[7] = 0xD17ull & m7;
    s[8] = 0xCADBull & m8;
    s[9] = 0xCC4Eull & m9;
    s[10] = 0x15E1ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0xEE2Eull & m3;
    s[4] = 0x3076ull & m4;
    s[5] = 0xE45Cull & m5;
    s[6] = 0x3B75ull & m6;
    s[7] = 0xEF4Dull & m7;
    s[8] = 0xC4CEull & m8;
    s[9] = 0x9AEEull & m9;
    s[10] = 0x5739ull & m10;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x24D3ull & m3;
    s[4] = 0xADE6ull & m4;
    s[5] = 0xBDF6ull & m5;
    s[6] = 0x5301ull & m6;
    s[7] = 0x933Full & m7;
    s[8] = 0xBEC4ull & m8;
    s[9] = 0x8B10ull & m9;
    s[10] = 0x40A7ull & m10;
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
  sc_core::sc_out<bool> arst_n{"arst_n"};
  sc_core::sc_out<std::uint64_t> valid_in{"valid_in"};
  sc_core::sc_out<std::uint64_t> phase{"phase"};
  sc_core::sc_out<std::uint64_t> sample_buffer_0{"sample_buffer_0"};
  sc_core::sc_out<std::uint64_t> sample_buffer_1{"sample_buffer_1"};
  sc_core::sc_out<std::uint64_t> sample_buffer_2{"sample_buffer_2"};
  sc_core::sc_out<std::uint64_t> sample_buffer_3{"sample_buffer_3"};
  sc_core::sc_out<std::uint64_t> sample_buffer_4{"sample_buffer_4"};
  sc_core::sc_out<std::uint64_t> sample_buffer_5{"sample_buffer_5"};
  sc_core::sc_out<std::uint64_t> sample_buffer_6{"sample_buffer_6"};
  sc_core::sc_out<std::uint64_t> sample_buffer_7{"sample_buffer_7"};
  sc_core::sc_in<std::uint64_t> filter_out{"filter_out"};
  sc_core::sc_in<std::uint64_t> valid{"valid"};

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
    arst_n.write(s[0] != 0);
    valid_in.write(s[1]);
    phase.write(s[2]);
    sample_buffer_0.write(s[3]);
    sample_buffer_1.write(s[4]);
    sample_buffer_2.write(s[5]);
    sample_buffer_3.write(s[6]);
    sample_buffer_4.write(s[7]);
    sample_buffer_5.write(s[8]);
    sample_buffer_6.write(s[9]);
    sample_buffer_7.write(s[10]);
  }

  void record(std::size_t index) {
    outs[index][0] = filter_out.read();
    outs[index][1] = valid.read();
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

    std::cout << "[sc] poly_filter M_P: " << failures << " failure(s)\n";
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
      rq.arst_n = stim[static_cast<std::size_t>(n)][0];
      rq.valid_in = stim[static_cast<std::size_t>(n)][1];
      rq.phase = stim[static_cast<std::size_t>(n)][2];
      rq.sample_buffer_0 = stim[static_cast<std::size_t>(n)][3];
      rq.sample_buffer_1 = stim[static_cast<std::size_t>(n)][4];
      rq.sample_buffer_2 = stim[static_cast<std::size_t>(n)][5];
      rq.sample_buffer_3 = stim[static_cast<std::size_t>(n)][6];
      rq.sample_buffer_4 = stim[static_cast<std::size_t>(n)][7];
      rq.sample_buffer_5 = stim[static_cast<std::size_t>(n)][8];
      rq.sample_buffer_6 = stim[static_cast<std::size_t>(n)][9];
      rq.sample_buffer_7 = stim[static_cast<std::size_t>(n)][10];
      const Response want = PolyFilterContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.filter_out && outs[static_cast<std::size_t>(n)][1] == want.valid,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.filter_out));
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
      rq.arst_n = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.valid_in = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.phase = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.sample_buffer_0 = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.sample_buffer_1 = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.sample_buffer_2 = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.sample_buffer_3 = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.sample_buffer_4 = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.sample_buffer_5 = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.sample_buffer_6 = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      rq.sample_buffer_7 = static_cast<std::uint64_t>(i * 5 + 10) & mask_of(kInputWidths[10]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = PolyFilterContractView<>::apply(ref, rq);
      expect(got.filter_out == want.filter_out && got.valid == want.valid, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] poly_filter M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> arst_n{"arst_n"};
  sc_core::sc_signal<std::uint64_t> valid_in{"valid_in"};
  sc_core::sc_signal<std::uint64_t> phase{"phase"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_0{"sample_buffer_0"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_1{"sample_buffer_1"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_2{"sample_buffer_2"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_3{"sample_buffer_3"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_4{"sample_buffer_4"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_5{"sample_buffer_5"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_6{"sample_buffer_6"};
  sc_core::sc_signal<std::uint64_t> sample_buffer_7{"sample_buffer_7"};
  sc_core::sc_signal<std::uint64_t> filter_out{"filter_out"};
  sc_core::sc_signal<std::uint64_t> valid{"valid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  PolyFilterCycle<> dut{"dut"};
  dut.clk(clk);
  dut.arst_n(arst_n);
  dut.valid_in(valid_in);
  dut.phase(phase);
  dut.sample_buffer_0(sample_buffer_0);
  dut.sample_buffer_1(sample_buffer_1);
  dut.sample_buffer_2(sample_buffer_2);
  dut.sample_buffer_3(sample_buffer_3);
  dut.sample_buffer_4(sample_buffer_4);
  dut.sample_buffer_5(sample_buffer_5);
  dut.sample_buffer_6(sample_buffer_6);
  dut.sample_buffer_7(sample_buffer_7);
  dut.filter_out(filter_out);
  dut.valid(valid);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.arst_n(arst_n);
  driver.valid_in(valid_in);
  driver.phase(phase);
  driver.sample_buffer_0(sample_buffer_0);
  driver.sample_buffer_1(sample_buffer_1);
  driver.sample_buffer_2(sample_buffer_2);
  driver.sample_buffer_3(sample_buffer_3);
  driver.sample_buffer_4(sample_buffer_4);
  driver.sample_buffer_5(sample_buffer_5);
  driver.sample_buffer_6(sample_buffer_6);
  driver.sample_buffer_7(sample_buffer_7);
  driver.filter_out(filter_out);
  driver.valid(valid);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
PolyFilterArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] POLY_FILTER PAIR PASS\n"
                              : "[sc] POLY_FILTER PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
