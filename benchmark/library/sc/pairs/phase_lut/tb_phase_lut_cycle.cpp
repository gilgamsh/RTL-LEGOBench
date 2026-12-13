// SPDX-License-Identifier: MIT

// Testbench for the phase_lut companion pair.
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

#include "phase_lut_arch.h"
#include "phase_lut_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::phase_lut::Params;
using cbb_sc::phase_lut::PhaseLutArch;
using cbb_sc::phase_lut::PhaseLutContractView;
using cbb_sc::phase_lut::PhaseLutCycle;
using cbb_sc::phase_lut::Request;
using cbb_sc::phase_lut::Response;
using cbb_sc::phase_lut::PhaseLutContractView;

namespace {
constexpr int kNumCycles = 24;
constexpr int kNumInputs = 2;
constexpr int kInputWidths[kNumInputs] = {Params::kNbwIn, Params::kNbwIn};
constexpr int kNumOutputs = 1;
constexpr int kOutputWidths[kNumOutputs] = {Params::kNbwPhase};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(Params::kNbwIn);
  const std::uint64_t m1 = mask_of(Params::kNbwIn);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x3Full & m0;
    s[1] = 0x3Full & m1;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x20ull & m0;
    s[1] = 0x0ull & m1;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x20ull & m1;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x3Full & m0;
    s[1] = 0x0ull & m1;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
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
  sc_core::sc_out<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_out<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_in<std::uint64_t> o_phase{"o_phase"};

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
    i_data_i.write(s[0]);
    i_data_q.write(s[1]);
  }

  void record(std::size_t index) {
    outs[index][0] = o_phase.read();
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

    std::cout << "[sc] phase_lut M_P: " << failures << " failure(s)\n";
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
    for (int n = 0; n < kNumCycles; ++n) {
      Request rq;
      rq.i_data_i = stim[static_cast<std::size_t>(n)][0];
      rq.i_data_q = stim[static_cast<std::size_t>(n)][1];
      const Response want = PhaseLutContractView<>::apply(rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.o_phase,
             "M_A/M_P mismatch on cycle " + std::to_string(n));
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
    for (int i = 0; i < 4; ++i) {
      Request rq;
      rq.i_data_i = static_cast<std::uint64_t>(i * 3 + 0) & mask_of(kInputWidths[0]);
      rq.i_data_q = static_cast<std::uint64_t>(i * 3 + 1) & mask_of(kInputWidths[1]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = PhaseLutContractView<>::apply(rq);
      expect(got.o_phase == want.o_phase, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] phase_lut M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_signal<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_signal<std::uint64_t> o_phase{"o_phase"};

  ScClock clock{"clock"};
  clock.clk(clk);

  PhaseLutCycle<> dut{"dut"};
  dut.i_data_i(i_data_i);
  dut.i_data_q(i_data_q);
  dut.o_phase(o_phase);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_data_i(i_data_i);
  driver.i_data_q(i_data_q);
  driver.o_phase(o_phase);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
PhaseLutArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] PHASE_LUT PAIR PASS\n"
                              : "[sc] PHASE_LUT PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
