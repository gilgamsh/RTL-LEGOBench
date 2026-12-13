// SPDX-License-Identifier: MIT

// Testbench for the helmholtz_resonator companion pair.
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

#include "helmholtz_resonator_arch.h"
#include "helmholtz_resonator_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::helmholtz_resonator::Params;
using cbb_sc::helmholtz_resonator::HelmholtzResonatorArch;
using cbb_sc::helmholtz_resonator::HelmholtzResonatorContractView;
using cbb_sc::helmholtz_resonator::HelmholtzResonatorCycle;
using cbb_sc::helmholtz_resonator::Request;
using cbb_sc::helmholtz_resonator::Response;
using cbb_sc::helmholtz_resonator::HelmholtzState;
using cbb_sc::helmholtz_resonator::HelmholtzResonatorContractView;

namespace {
constexpr int kNumCycles = 53;
constexpr int kNumInputs = 5;
constexpr int kInputWidths[kNumInputs] = {1, 1, Params::kWidth, 16, 8};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {1, Params::kWidth};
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
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x1ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x80ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x3E8ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x7D0ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0xBB8ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0xFA0ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x1388ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x1770ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x1B58ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x1F40ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x2328ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0xC8ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x1ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    s[4] = 0x40ull;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
    s[3] = lcg(state) & m3;
    s[4] = lcg(state) & m4;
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
  sc_core::sc_out<std::uint64_t> target_freq{"target_freq"};
  sc_core::sc_out<std::uint64_t> q_factor{"q_factor"};
  sc_core::sc_in<std::uint64_t> cal_done{"cal_done"};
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
    target_freq.write(s[3]);
    q_factor.write(s[4]);
  }

  void record(std::size_t index) {
    outs[index][0] = cal_done.read();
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

    std::cout << "[sc] helmholtz_resonator M_P: " << failures << " failure(s)\n";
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
    HelmholtzState ref;
    for (int n = 0; n < kNumCycles; ++n) {
      Request rq;
      rq.rst = stim[static_cast<std::size_t>(n)][0] != 0;
      rq.calibrate = stim[static_cast<std::size_t>(n)][1] != 0;
      rq.audio_in = stim[static_cast<std::size_t>(n)][2];
      rq.target_freq = stim[static_cast<std::size_t>(n)][3];
      rq.q_factor = stim[static_cast<std::size_t>(n)][4];
      const Response want = HelmholtzResonatorContractView<>::step(ref, rq);
      const std::size_t i = static_cast<std::size_t>(n);
      expect(outs[i][0] == (want.cal_done ? 1u : 0u),
             "M_A/M_P cal_done mismatch on cycle " + std::to_string(n));
      expect(outs[i][1] == want.audio_out,
             "M_A/M_P audio_out mismatch on cycle " + std::to_string(n) + ": m_p=" +
                 hex(outs[i][1]) + " m_a=" + hex(want.audio_out));
    }
  }

  void check_corners() {
    // Hand-computed FSM walk with target_freq == the 100 reset value of
    // current_freq, so error_percent is 0 and the very next CALIBRATING step
    // declares DONE.
    HelmholtzState st;
    Request rq;
    rq.rst = false;
    rq.calibrate = true;
    rq.target_freq = 100;
    rq.q_factor = 0;
    Response rsp = HelmholtzResonatorContractView<>::step(st, rq);
    expect(st.state == 1 && !rsp.cal_done, "M_A IDLE -> CALIBRATING");
    rsp = HelmholtzResonatorContractView<>::step(st, rq);
    expect(st.state == 2 && !rsp.cal_done, "M_A CALIBRATING -> DONE");
    rq.calibrate = false;
    rsp = HelmholtzResonatorContractView<>::step(st, rq);
    expect(st.state == 3 && rsp.cal_done, "M_A DONE -> PROCESSING and cal_done");
    // Reset restores the seed values from the RTL.
    rq.rst = true;
    rsp = HelmholtzResonatorContractView<>::step(st, rq);
    expect(st.state == 0 && st.calibration_factor == 128 && st.current_freq == 100,
           "M_A reset seeds");
    expect(rsp.audio_out == 0, "M_A reset clears audio_out");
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
    HelmholtzState ref;
    for (int i = 0; i < 8; ++i) {
      Request rq;
      rq.rst = (i < 1);
      rq.calibrate = (i % 3) != 0;
      rq.audio_in = static_cast<std::uint64_t>(i * 37) & 0xFFFF;
      rq.target_freq = static_cast<std::uint64_t>(100 + i);
      rq.q_factor = 100;
      req.write(rq);
      const Response got = rsp.read();
      const Response want = HelmholtzResonatorContractView<>::step(ref, rq);
      expect(got.cal_done == want.cal_done && got.audio_out == want.audio_out,
             "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] helmholtz_resonator M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> target_freq{"target_freq"};
  sc_core::sc_signal<std::uint64_t> q_factor{"q_factor"};
  sc_core::sc_signal<std::uint64_t> cal_done{"cal_done"};
  sc_core::sc_signal<std::uint64_t> audio_out{"audio_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  HelmholtzResonatorCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.calibrate(calibrate);
  dut.audio_in(audio_in);
  dut.target_freq(target_freq);
  dut.q_factor(q_factor);
  dut.cal_done(cal_done);
  dut.audio_out(audio_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.calibrate(calibrate);
  driver.audio_in(audio_in);
  driver.target_freq(target_freq);
  driver.q_factor(q_factor);
  driver.cal_done(cal_done);
  driver.audio_out(audio_out);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
HelmholtzResonatorArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] HELMHOLTZ_RESONATOR PAIR PASS\n"
                              : "[sc] HELMHOLTZ_RESONATOR PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
