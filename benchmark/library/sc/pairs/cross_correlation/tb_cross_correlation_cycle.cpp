// SPDX-License-Identifier: MIT

// Testbench for the cross_correlation companion pair.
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

#include "cross_correlation_arch.h"
#include "cross_correlation_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::cross_correlation::Params;
using cbb_sc::cross_correlation::CrossCorrelationArch;
using cbb_sc::cross_correlation::CrossCorrelationContractView;
using cbb_sc::cross_correlation::CrossCorrelationCycle;
using cbb_sc::cross_correlation::Request;
using cbb_sc::cross_correlation::Response;
using cbb_sc::cross_correlation::State;
using cbb_sc::cross_correlation::CrossCorrelationContractView;

namespace {
constexpr int kNumCycles = 40;
constexpr int kNumInputs = 5;
constexpr int kInputWidths[kNumInputs] = {1, Params::kNbwDataIn * Params::kNsDataIn, Params::kNbwDataIn * Params::kNsDataIn, Params::kNsDataIn, Params::kNsDataIn};
constexpr int kNumOutputs = 1;
constexpr int kOutputWidths[kNumOutputs] = {Params::kNbwEnergy};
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
  const std::uint64_t m1 = mask_of(Params::kNbwDataIn * Params::kNsDataIn);
  const std::uint64_t m2 = mask_of(Params::kNbwDataIn * Params::kNsDataIn);
  const std::uint64_t m3 = mask_of(Params::kNsDataIn);
  const std::uint64_t m4 = mask_of(Params::kNsDataIn);
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1D3ull & m1;
    s[2] = 0x202ull & m2;
    s[3] = 0x16ull & m3;
    s[4] = 0xFull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3BFull & m1;
    s[2] = 0x2DFull & m2;
    s[3] = 0x10ull & m3;
    s[4] = 0xBull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2EFull & m1;
    s[2] = 0x1D1ull & m2;
    s[3] = 0x17ull & m3;
    s[4] = 0x0ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x36Eull & m1;
    s[2] = 0x3B7ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1Dull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0xB8ull & m1;
    s[2] = 0x11Eull & m2;
    s[3] = 0x1Eull & m3;
    s[4] = 0xEull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x149ull & m1;
    s[2] = 0x2FCull & m2;
    s[3] = 0xDull & m3;
    s[4] = 0x1Cull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x62ull & m1;
    s[2] = 0x3CCull & m2;
    s[3] = 0x1Bull & m3;
    s[4] = 0x0ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x170ull & m1;
    s[2] = 0xEAull & m2;
    s[3] = 0xEull & m3;
    s[4] = 0x6ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xEAull & m1;
    s[2] = 0x81ull & m2;
    s[3] = 0x4ull & m3;
    s[4] = 0xBull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3FFull & m1;
    s[2] = 0x3FFull & m2;
    s[3] = 0x1Full & m3;
    s[4] = 0x1Full & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3FFull & m1;
    s[2] = 0x3FFull & m2;
    s[3] = 0x1Full & m3;
    s[4] = 0x1Full & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3EDull & m1;
    s[2] = 0x3C3ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0xAull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x11Dull & m1;
    s[2] = 0x9Cull & m2;
    s[3] = 0x2ull & m3;
    s[4] = 0x19ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2B5ull & m1;
    s[2] = 0x236ull & m2;
    s[3] = 0xDull & m3;
    s[4] = 0xCull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1C1ull & m1;
    s[2] = 0x3F5ull & m2;
    s[3] = 0x7ull & m3;
    s[4] = 0x15ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x31Bull & m1;
    s[2] = 0x9Eull & m2;
    s[3] = 0x18ull & m3;
    s[4] = 0x1ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1CAull & m1;
    s[2] = 0x295ull & m2;
    s[3] = 0x1Aull & m3;
    s[4] = 0xFull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xECull & m1;
    s[2] = 0x3A6ull & m2;
    s[3] = 0xBull & m3;
    s[4] = 0x12ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3D4ull & m1;
    s[2] = 0x35Aull & m2;
    s[3] = 0x7ull & m3;
    s[4] = 0x1Cull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x93ull & m1;
    s[2] = 0x51ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x18ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2B0ull & m1;
    s[2] = 0x61ull & m2;
    s[3] = 0x1Aull & m3;
    s[4] = 0x1Dull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x34ull & m1;
    s[2] = 0x317ull & m2;
    s[3] = 0xFull & m3;
    s[4] = 0x1Dull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x195ull & m1;
    s[2] = 0x231ull & m2;
    s[3] = 0xAull & m3;
    s[4] = 0x8ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xF0ull & m1;
    s[2] = 0x39ull & m2;
    s[3] = 0xCull & m3;
    s[4] = 0xDull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x90ull & m1;
    s[2] = 0x348ull & m2;
    s[3] = 0x1Dull & m3;
    s[4] = 0x5ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xCBull & m1;
    s[2] = 0x3ECull & m2;
    s[3] = 0x11ull & m3;
    s[4] = 0xAull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x290ull & m1;
    s[2] = 0x176ull & m2;
    s[3] = 0x15ull & m3;
    s[4] = 0x6ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1E5ull & m1;
    s[2] = 0xE3ull & m2;
    s[3] = 0x10ull & m3;
    s[4] = 0xFull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3BEull & m1;
    s[2] = 0x167ull & m2;
    s[3] = 0x5ull & m3;
    s[4] = 0xFull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xCDull & m1;
    s[2] = 0x269ull & m2;
    s[3] = 0x9ull & m3;
    s[4] = 0x3ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2F5ull & m1;
    s[2] = 0x29Cull & m2;
    s[3] = 0xDull & m3;
    s[4] = 0x2ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x18Full & m1;
    s[2] = 0x182ull & m2;
    s[3] = 0x2ull & m3;
    s[4] = 0x9ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x81ull & m1;
    s[2] = 0x3B0ull & m2;
    s[3] = 0x14ull & m3;
    s[4] = 0xCull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xEAull & m1;
    s[2] = 0x344ull & m2;
    s[3] = 0xEull & m3;
    s[4] = 0x13ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xF3ull & m1;
    s[2] = 0x3B5ull & m2;
    s[3] = 0x9ull & m3;
    s[4] = 0x7ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xC3ull & m1;
    s[2] = 0x312ull & m2;
    s[3] = 0x1Dull & m3;
    s[4] = 0x1Bull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x27Eull & m1;
    s[2] = 0x1E0ull & m2;
    s[3] = 0xFull & m3;
    s[4] = 0xDull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xEAull & m1;
    s[2] = 0xB7ull & m2;
    s[3] = 0x1Aull & m3;
    s[4] = 0x6ull & m4;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x23Eull & m1;
    s[2] = 0x154ull & m2;
    s[3] = 0x4ull & m3;
    s[4] = 0x18ull & m4;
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
  sc_core::sc_out<std::uint64_t> i_enable{"i_enable"};
  sc_core::sc_out<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_out<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_out<std::uint64_t> i_conj_seq_i{"i_conj_seq_i"};
  sc_core::sc_out<std::uint64_t> i_conj_seq_q{"i_conj_seq_q"};
  sc_core::sc_in<std::uint64_t> o_energy{"o_energy"};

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
    i_enable.write(s[0]);
    i_data_i.write(s[1]);
    i_data_q.write(s[2]);
    i_conj_seq_i.write(s[3]);
    i_conj_seq_q.write(s[4]);
  }

  void record(std::size_t index) {
    outs[index][0] = o_energy.read();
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

    std::cout << "[sc] cross_correlation M_P: " << failures << " failure(s)\n";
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
      rq.i_enable = stim[static_cast<std::size_t>(n)][0];
      rq.i_data_i = stim[static_cast<std::size_t>(n)][1];
      rq.i_data_q = stim[static_cast<std::size_t>(n)][2];
      rq.i_conj_seq_i = stim[static_cast<std::size_t>(n)][3];
      rq.i_conj_seq_q = stim[static_cast<std::size_t>(n)][4];
      const Response want = CrossCorrelationContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.o_energy,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.o_energy));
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
      rq.i_enable = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.i_data_i = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.i_data_q = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.i_conj_seq_i = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.i_conj_seq_q = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = CrossCorrelationContractView<>::apply(ref, rq);
      expect(got.o_energy == want.o_energy, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] cross_correlation M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> i_enable{"i_enable"};
  sc_core::sc_signal<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_signal<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_signal<std::uint64_t> i_conj_seq_i{"i_conj_seq_i"};
  sc_core::sc_signal<std::uint64_t> i_conj_seq_q{"i_conj_seq_q"};
  sc_core::sc_signal<std::uint64_t> o_energy{"o_energy"};

  ScClock clock{"clock"};
  clock.clk(clk);

  CrossCorrelationCycle<> dut{"dut"};
  dut.clk(clk);
  dut.i_enable(i_enable);
  dut.i_data_i(i_data_i);
  dut.i_data_q(i_data_q);
  dut.i_conj_seq_i(i_conj_seq_i);
  dut.i_conj_seq_q(i_conj_seq_q);
  dut.o_energy(o_energy);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_enable(i_enable);
  driver.i_data_i(i_data_i);
  driver.i_data_q(i_data_q);
  driver.i_conj_seq_i(i_conj_seq_i);
  driver.i_conj_seq_q(i_conj_seq_q);
  driver.o_energy(o_energy);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
CrossCorrelationArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] CROSS_CORRELATION PAIR PASS\n"
                              : "[sc] CROSS_CORRELATION PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
