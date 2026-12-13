// SPDX-License-Identifier: MIT

// Testbench for the dynamic_equalizer companion pair.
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

#include "dynamic_equalizer_arch.h"
#include "dynamic_equalizer_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::dynamic_equalizer::Params;
using cbb_sc::dynamic_equalizer::DynamicEqualizerArch;
using cbb_sc::dynamic_equalizer::DynamicEqualizerContractView;
using cbb_sc::dynamic_equalizer::DynamicEqualizerCycle;
using cbb_sc::dynamic_equalizer::Request;
using cbb_sc::dynamic_equalizer::Response;
using cbb_sc::dynamic_equalizer::State;
using cbb_sc::dynamic_equalizer::DynamicEqualizerContractView;

namespace {
constexpr int kNumCycles = 60;
constexpr int kNumInputs = 3;
constexpr int kInputWidths[kNumInputs] = {1, Params::kDataWidth, Params::kDataWidth};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kDataWidth, Params::kDataWidth};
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
  const std::uint64_t m1 = mask_of(Params::kDataWidth);
  const std::uint64_t m2 = mask_of(Params::kDataWidth);
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x946Full & m1;
    s[2] = 0x2AC7ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x8BEull & m1;
    s[2] = 0x9D0Dull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD8F5ull & m1;
    s[2] = 0xC224ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB756ull & m1;
    s[2] = 0x42B7ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x624Dull & m1;
    s[2] = 0x88E6ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x7FFFull & m1;
    s[2] = 0x8000ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x7FFFull & m1;
    s[2] = 0x8000ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x7FFFull & m1;
    s[2] = 0x8000ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2BEAull & m1;
    s[2] = 0xFF19ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD7ADull & m1;
    s[2] = 0xA06ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xDCD2ull & m1;
    s[2] = 0xB7CEull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1D77ull & m1;
    s[2] = 0x6947ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1214ull & m1;
    s[2] = 0xBCFBull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5807ull & m1;
    s[2] = 0x6E9Dull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB9BFull & m1;
    s[2] = 0xBCC4ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9003ull & m1;
    s[2] = 0xA0F7ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2BE5ull & m1;
    s[2] = 0xF2B8ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5AF2ull & m1;
    s[2] = 0xF756ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE518ull & m1;
    s[2] = 0x53C1ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5D32ull & m1;
    s[2] = 0x5B69ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x4000ull & m1;
    s[2] = 0x4000ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x4000ull & m1;
    s[2] = 0x4000ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x327Cull & m1;
    s[2] = 0xDA2Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x13EFull & m1;
    s[2] = 0x8D16ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x8FA8ull & m1;
    s[2] = 0xA95Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x37D4ull & m1;
    s[2] = 0xBD43ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x93B4ull & m1;
    s[2] = 0x9C0Dull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE8D2ull & m1;
    s[2] = 0x6FC4ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x844Full & m1;
    s[2] = 0x4C8Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x36D9ull & m1;
    s[2] = 0x3D21ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xFC6Cull & m1;
    s[2] = 0x79DEull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xA811ull & m1;
    s[2] = 0x48EFull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3360ull & m1;
    s[2] = 0xC41Dull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x55A3ull & m1;
    s[2] = 0xE60Cull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x114Bull & m1;
    s[2] = 0x1CA1ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD51Bull & m1;
    s[2] = 0xC969ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xBF6ull & m1;
    s[2] = 0x533Cull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x7386ull & m1;
    s[2] = 0x685ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x71C4ull & m1;
    s[2] = 0x1D1Eull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE3E1ull & m1;
    s[2] = 0x2F85ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0xB139ull & m1;
    s[2] = 0x82Dull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xC106ull & m1;
    s[2] = 0xFB2Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x62FAull & m1;
    s[2] = 0x12F0ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x26D9ull & m1;
    s[2] = 0x8754ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xEE92ull & m1;
    s[2] = 0x64AEull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xEB00ull & m1;
    s[2] = 0x975Eull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6E91ull & m1;
    s[2] = 0x2EEDull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x34FEull & m1;
    s[2] = 0x56E0ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x7A2Eull & m1;
    s[2] = 0x8191ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3334ull & m1;
    s[2] = 0xD7EFull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5471ull & m1;
    s[2] = 0x607ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE3AEull & m1;
    s[2] = 0xAF80ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD433ull & m1;
    s[2] = 0x5486ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD343ull & m1;
    s[2] = 0x239Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x7A12ull & m1;
    s[2] = 0x972Bull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xD9A7ull & m1;
    s[2] = 0xD1B9ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x9903ull & m1;
    s[2] = 0x1A60ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x91D8ull & m1;
    s[2] = 0x3786ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xCF5ull & m1;
    s[2] = 0x4746ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xAA3Dull & m1;
    s[2] = 0xDC64ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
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
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<std::uint64_t> data_in_real{"data_in_real"};
  sc_core::sc_out<std::uint64_t> data_in_imag{"data_in_imag"};
  sc_core::sc_in<std::uint64_t> data_out_real{"data_out_real"};
  sc_core::sc_in<std::uint64_t> data_out_imag{"data_out_imag"};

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
    rst_n.write(s[0] != 0);
    data_in_real.write(s[1]);
    data_in_imag.write(s[2]);
  }

  void record(std::size_t index) {
    outs[index][0] = data_out_real.read();
    outs[index][1] = data_out_imag.read();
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

    std::cout << "[sc] dynamic_equalizer M_P: " << failures << " failure(s)\n";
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
      rq.rst_n = stim[static_cast<std::size_t>(n)][0];
      rq.data_in_real = stim[static_cast<std::size_t>(n)][1];
      rq.data_in_imag = stim[static_cast<std::size_t>(n)][2];
      const Response want = DynamicEqualizerContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.data_out_real && outs[static_cast<std::size_t>(n)][1] == want.data_out_imag,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.data_out_real));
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
      rq.rst_n = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.data_in_real = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.data_in_imag = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = DynamicEqualizerContractView<>::apply(ref, rq);
      expect(got.data_out_real == want.data_out_real && got.data_out_imag == want.data_out_imag, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] dynamic_equalizer M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<std::uint64_t> data_in_real{"data_in_real"};
  sc_core::sc_signal<std::uint64_t> data_in_imag{"data_in_imag"};
  sc_core::sc_signal<std::uint64_t> data_out_real{"data_out_real"};
  sc_core::sc_signal<std::uint64_t> data_out_imag{"data_out_imag"};

  ScClock clock{"clock"};
  clock.clk(clk);

  DynamicEqualizerCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst_n(rst_n);
  dut.data_in_real(data_in_real);
  dut.data_in_imag(data_in_imag);
  dut.data_out_real(data_out_real);
  dut.data_out_imag(data_out_imag);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.data_in_real(data_in_real);
  driver.data_in_imag(data_in_imag);
  driver.data_out_real(data_out_real);
  driver.data_out_imag(data_out_imag);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
DynamicEqualizerArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] DYNAMIC_EQUALIZER PAIR PASS\n"
                              : "[sc] DYNAMIC_EQUALIZER PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
