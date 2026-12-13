// SPDX-License-Identifier: MIT

// Testbench for the oh_mux3 companion pair.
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

#include "oh_mux3_arch.h"
#include "oh_mux3_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::oh_mux3::Params;
using cbb_sc::oh_mux3::OhMux3Arch;
using cbb_sc::oh_mux3::OhMux3ContractView;
using cbb_sc::oh_mux3::OhMux3Cycle;
using cbb_sc::oh_mux3::Request;
using cbb_sc::oh_mux3::Response;
using cbb_sc::oh_mux3::OhMux3ContractView;

namespace {
constexpr int kNumCycles = 32;
constexpr int kNumInputs = 6;
constexpr int kInputWidths[kNumInputs] = {1, 1, 1, Params::kDw, Params::kDw, Params::kDw};
constexpr int kNumOutputs = 1;
constexpr int kOutputWidths[kNumOutputs] = {Params::kDw};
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
  const std::uint64_t m3 = mask_of(Params::kDw);
  const std::uint64_t m4 = mask_of(Params::kDw);
  const std::uint64_t m5 = mask_of(Params::kDw);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0xAAull & m3;
    s[4] = 0xBBull & m4;
    s[5] = 0xCCull & m5;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0xAAull & m3;
    s[4] = 0xBBull & m4;
    s[5] = 0xCCull & m5;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0xAAull & m3;
    s[4] = 0xBBull & m4;
    s[5] = 0xCCull & m5;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0xFull & m3;
    s[4] = 0xF0ull & m4;
    s[5] = 0x0ull & m5;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0xFFull & m3;
    s[4] = 0xFull & m4;
    s[5] = 0x33ull & m5;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0xFFull & m3;
    s[4] = 0xFFull & m4;
    s[5] = 0xFFull & m5;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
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
  sc_core::sc_out<std::uint64_t> sel0{"sel0"};
  sc_core::sc_out<std::uint64_t> sel1{"sel1"};
  sc_core::sc_out<std::uint64_t> sel2{"sel2"};
  sc_core::sc_out<std::uint64_t> in0{"in0"};
  sc_core::sc_out<std::uint64_t> in1{"in1"};
  sc_core::sc_out<std::uint64_t> in2{"in2"};
  sc_core::sc_in<std::uint64_t> out{"out"};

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
    sel0.write(s[0]);
    sel1.write(s[1]);
    sel2.write(s[2]);
    in0.write(s[3]);
    in1.write(s[4]);
    in2.write(s[5]);
  }

  void record(std::size_t index) {
    outs[index][0] = out.read();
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

    std::cout << "[sc] oh_mux3 M_P: " << failures << " failure(s)\n";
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
      rq.sel0 = stim[static_cast<std::size_t>(n)][0];
      rq.sel1 = stim[static_cast<std::size_t>(n)][1];
      rq.sel2 = stim[static_cast<std::size_t>(n)][2];
      rq.in0 = stim[static_cast<std::size_t>(n)][3];
      rq.in1 = stim[static_cast<std::size_t>(n)][4];
      rq.in2 = stim[static_cast<std::size_t>(n)][5];
      const Response want = OhMux3ContractView<>::apply(rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.out,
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
      rq.sel0 = static_cast<std::uint64_t>(i * 3 + 0) & mask_of(kInputWidths[0]);
      rq.sel1 = static_cast<std::uint64_t>(i * 3 + 1) & mask_of(kInputWidths[1]);
      rq.sel2 = static_cast<std::uint64_t>(i * 3 + 2) & mask_of(kInputWidths[2]);
      rq.in0 = static_cast<std::uint64_t>(i * 3 + 3) & mask_of(kInputWidths[3]);
      rq.in1 = static_cast<std::uint64_t>(i * 3 + 4) & mask_of(kInputWidths[4]);
      rq.in2 = static_cast<std::uint64_t>(i * 3 + 5) & mask_of(kInputWidths[5]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = OhMux3ContractView<>::apply(rq);
      expect(got.out == want.out, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] oh_mux3 M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> sel0{"sel0"};
  sc_core::sc_signal<std::uint64_t> sel1{"sel1"};
  sc_core::sc_signal<std::uint64_t> sel2{"sel2"};
  sc_core::sc_signal<std::uint64_t> in0{"in0"};
  sc_core::sc_signal<std::uint64_t> in1{"in1"};
  sc_core::sc_signal<std::uint64_t> in2{"in2"};
  sc_core::sc_signal<std::uint64_t> out{"out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  OhMux3Cycle<> dut{"dut"};
  dut.sel0(sel0);
  dut.sel1(sel1);
  dut.sel2(sel2);
  dut.in0(in0);
  dut.in1(in1);
  dut.in2(in2);
  dut.out(out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.sel0(sel0);
  driver.sel1(sel1);
  driver.sel2(sel2);
  driver.in0(in0);
  driver.in1(in1);
  driver.in2(in2);
  driver.out(out);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
OhMux3Arch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] OH_MUX3 PAIR PASS\n"
                              : "[sc] OH_MUX3 PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
