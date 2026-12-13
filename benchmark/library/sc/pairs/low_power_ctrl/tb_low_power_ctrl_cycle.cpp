// SPDX-License-Identifier: MIT

// Testbench for the low_power_ctrl companion pair.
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

#include "low_power_ctrl_arch.h"
#include "low_power_ctrl_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::low_power_ctrl::Params;
using cbb_sc::low_power_ctrl::LowPowerCtrlArch;
using cbb_sc::low_power_ctrl::LowPowerCtrlContractView;
using cbb_sc::low_power_ctrl::LowPowerCtrlCycle;
using cbb_sc::low_power_ctrl::Request;
using cbb_sc::low_power_ctrl::Response;
using cbb_sc::low_power_ctrl::State;
using cbb_sc::low_power_ctrl::LowPowerCtrlContractView;

namespace {
constexpr int kNumCycles = 64;
constexpr int kNumInputs = 8;
constexpr int kInputWidths[kNumInputs] = {1, 1, 1, 1, 1, 1, 1, 1};
constexpr int kNumOutputs = 5;
constexpr int kOutputWidths[kNumOutputs] = {1, 1, 1, 1, 1};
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
  const std::uint64_t m5 = mask_of(1);
  const std::uint64_t m6 = mask_of(1);
  const std::uint64_t m7 = mask_of(1);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x1ull & m7;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x1ull & m7;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x1ull & m7;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x1ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x0ull & m7;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x0ull & m7;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x1ull & m7;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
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
    s[6] = lcg(state) & m6;
    s[7] = lcg(state) & m7;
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
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<std::uint64_t> if_wakeup_i{"if_wakeup_i"};
  sc_core::sc_out<std::uint64_t> wr_fifo_full{"wr_fifo_full"};
  sc_core::sc_out<std::uint64_t> wr_fifo_empty{"wr_fifo_empty"};
  sc_core::sc_out<std::uint64_t> wr_valid_i{"wr_valid_i"};
  sc_core::sc_out<std::uint64_t> rd_valid_i{"rd_valid_i"};
  sc_core::sc_out<std::uint64_t> wr_done_i{"wr_done_i"};
  sc_core::sc_out<std::uint64_t> qreqn_i{"qreqn_i"};
  sc_core::sc_in<std::uint64_t> wr_flush_o{"wr_flush_o"};
  sc_core::sc_in<std::uint64_t> qacceptn_o{"qacceptn_o"};
  sc_core::sc_in<std::uint64_t> qactive_o{"qactive_o"};
  sc_core::sc_in<std::uint64_t> wr_fifo_push{"wr_fifo_push"};
  sc_core::sc_in<std::uint64_t> wr_fifo_pop{"wr_fifo_pop"};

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
    reset.write(s[0] != 0);
    if_wakeup_i.write(s[1]);
    wr_fifo_full.write(s[2]);
    wr_fifo_empty.write(s[3]);
    wr_valid_i.write(s[4]);
    rd_valid_i.write(s[5]);
    wr_done_i.write(s[6]);
    qreqn_i.write(s[7]);
  }

  void record(std::size_t index) {
    outs[index][0] = wr_flush_o.read();
    outs[index][1] = qacceptn_o.read();
    outs[index][2] = qactive_o.read();
    outs[index][3] = wr_fifo_push.read();
    outs[index][4] = wr_fifo_pop.read();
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

    std::cout << "[sc] low_power_ctrl M_P: " << failures << " failure(s)\n";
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
      rq.reset = stim[static_cast<std::size_t>(n)][0];
      rq.if_wakeup_i = stim[static_cast<std::size_t>(n)][1];
      rq.wr_fifo_full = stim[static_cast<std::size_t>(n)][2];
      rq.wr_fifo_empty = stim[static_cast<std::size_t>(n)][3];
      rq.wr_valid_i = stim[static_cast<std::size_t>(n)][4];
      rq.rd_valid_i = stim[static_cast<std::size_t>(n)][5];
      rq.wr_done_i = stim[static_cast<std::size_t>(n)][6];
      rq.qreqn_i = stim[static_cast<std::size_t>(n)][7];
      const Response want = LowPowerCtrlContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.wr_flush_o && outs[static_cast<std::size_t>(n)][1] == want.qacceptn_o && outs[static_cast<std::size_t>(n)][2] == want.qactive_o && outs[static_cast<std::size_t>(n)][3] == want.wr_fifo_push && outs[static_cast<std::size_t>(n)][4] == want.wr_fifo_pop,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.wr_flush_o));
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
      rq.reset = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.if_wakeup_i = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.wr_fifo_full = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.wr_fifo_empty = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.wr_valid_i = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.rd_valid_i = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.wr_done_i = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.qreqn_i = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = LowPowerCtrlContractView<>::apply(ref, rq);
      expect(got.wr_flush_o == want.wr_flush_o && got.qacceptn_o == want.qacceptn_o && got.qactive_o == want.qactive_o && got.wr_fifo_push == want.wr_fifo_push && got.wr_fifo_pop == want.wr_fifo_pop, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] low_power_ctrl M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<std::uint64_t> if_wakeup_i{"if_wakeup_i"};
  sc_core::sc_signal<std::uint64_t> wr_fifo_full{"wr_fifo_full"};
  sc_core::sc_signal<std::uint64_t> wr_fifo_empty{"wr_fifo_empty"};
  sc_core::sc_signal<std::uint64_t> wr_valid_i{"wr_valid_i"};
  sc_core::sc_signal<std::uint64_t> rd_valid_i{"rd_valid_i"};
  sc_core::sc_signal<std::uint64_t> wr_done_i{"wr_done_i"};
  sc_core::sc_signal<std::uint64_t> qreqn_i{"qreqn_i"};
  sc_core::sc_signal<std::uint64_t> wr_flush_o{"wr_flush_o"};
  sc_core::sc_signal<std::uint64_t> qacceptn_o{"qacceptn_o"};
  sc_core::sc_signal<std::uint64_t> qactive_o{"qactive_o"};
  sc_core::sc_signal<std::uint64_t> wr_fifo_push{"wr_fifo_push"};
  sc_core::sc_signal<std::uint64_t> wr_fifo_pop{"wr_fifo_pop"};

  ScClock clock{"clock"};
  clock.clk(clk);

  LowPowerCtrlCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.if_wakeup_i(if_wakeup_i);
  dut.wr_fifo_full(wr_fifo_full);
  dut.wr_fifo_empty(wr_fifo_empty);
  dut.wr_valid_i(wr_valid_i);
  dut.rd_valid_i(rd_valid_i);
  dut.wr_done_i(wr_done_i);
  dut.qreqn_i(qreqn_i);
  dut.wr_flush_o(wr_flush_o);
  dut.qacceptn_o(qacceptn_o);
  dut.qactive_o(qactive_o);
  dut.wr_fifo_push(wr_fifo_push);
  dut.wr_fifo_pop(wr_fifo_pop);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.if_wakeup_i(if_wakeup_i);
  driver.wr_fifo_full(wr_fifo_full);
  driver.wr_fifo_empty(wr_fifo_empty);
  driver.wr_valid_i(wr_valid_i);
  driver.rd_valid_i(rd_valid_i);
  driver.wr_done_i(wr_done_i);
  driver.qreqn_i(qreqn_i);
  driver.wr_flush_o(wr_flush_o);
  driver.qacceptn_o(qacceptn_o);
  driver.qactive_o(qactive_o);
  driver.wr_fifo_push(wr_fifo_push);
  driver.wr_fifo_pop(wr_fifo_pop);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
LowPowerCtrlArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] LOW_POWER_CTRL PAIR PASS\n"
                              : "[sc] LOW_POWER_CTRL PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
