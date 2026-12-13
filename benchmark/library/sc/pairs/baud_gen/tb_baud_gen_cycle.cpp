// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the baud_gen companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks two hand-derived properties: the sticky enable drops out when
//      the request is withdrawn and the peer is ready, and baudrate=0 makes the
//      RX divider pulse on every enabled cycle.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "baud_gen_arch.h"
#include "baud_gen_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::baud_gen::BaudGenArch;
using cbb_sc::baud_gen::BaudGenContractView;
using cbb_sc::baud_gen::BaudGenCycle;
using cbb_sc::baud_gen::BaudRequest;
using cbb_sc::baud_gen::BaudResponse;
using cbb_sc::baud_gen::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHold = 24;
constexpr int kSegments = 6;
constexpr int kMidRun = kResetCycles + kHold * kSegments;
constexpr int kTail = 8;
constexpr int kNumCycles = kMidRun + kTail;

struct Stim {
  // Active-LOW resets, matching the RTL ports.
  bool tx_rst_n = false;
  bool rx_rst_n = false;
  std::uint64_t baudrate = 0;
  bool tx_en = false;
  bool rx_en = false;
  bool tx_ready = true;
  bool rx_ready = true;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  const std::uint64_t rates[kSegments] = {1, 2, 3, 0, 5, 1};
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0xBA0Du;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].tx_rst_n = true;
    stim[static_cast<std::size_t>(i)].rx_rst_n = true;
  }
  for (int seg = 0; seg < kSegments; ++seg) {
    for (int i = 0; i < kHold; ++i) {
      const int n = kResetCycles + seg * kHold + i;
      Stim s;
      s.tx_rst_n = true;
      s.rx_rst_n = true;
      s.baudrate = rates[seg];
      s.tx_en = ((lcg(state) >> 4) & 1u) != 0;
      s.rx_en = ((lcg(state) >> 3) & 1u) != 0;
      s.tx_ready = ((lcg(state) >> 2) & 1u) != 0;
      s.rx_ready = ((lcg(state) >> 1) & 1u) != 0;
      stim[static_cast<std::size_t>(n)] = s;
    }
  }
  // Mid-run asynchronous reset pulses, one domain at a time (active low).
  for (int i = 0; i < 2; ++i) {
    stim[static_cast<std::size_t>(kMidRun + i)].tx_rst_n = false;
    stim[static_cast<std::size_t>(kMidRun + i)].baudrate = 2;
  }
  for (int i = 2; i < 4; ++i) {
    stim[static_cast<std::size_t>(kMidRun + i)].rx_rst_n = false;
    stim[static_cast<std::size_t>(kMidRun + i)].baudrate = 2;
  }
  // Tail: clear the RX divider, then hold baudrate = 0 so rx_baudcount is 0 and
  // the divider must pulse on every enabled cycle.
  for (int i = 4; i < kTail; ++i) {
    Stim s;
    s.tx_rst_n = true;
    s.rx_rst_n = (i > 4);
    s.baudrate = 0;
    s.rx_en = true;
    s.tx_en = true;
    s.tx_ready = true;
    s.rx_ready = true;
    stim[static_cast<std::size_t>(kMidRun + i)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> tx_rst{"tx_rst"};
  sc_core::sc_out<bool> rx_rst{"rx_rst"};
  sc_core::sc_out<std::uint64_t> baudrate{"baudrate"};
  sc_core::sc_out<bool> tx_en{"tx_en"};
  sc_core::sc_out<bool> rx_en{"rx_en"};
  sc_core::sc_out<bool> tx_ready{"tx_ready"};
  sc_core::sc_out<bool> rx_ready{"rx_ready"};
  sc_core::sc_in<bool> o_rx_en{"o_rx_en"};
  sc_core::sc_in<bool> o_tx_baud_clk{"o_tx_baud_clk"};
  sc_core::sc_in<bool> o_rx_baud_clk{"o_rx_baud_clk"};
  sc_core::sc_in<bool> o_tx_state{"o_tx_state"};
  sc_core::sc_in<bool> o_rx_state{"o_rx_state"};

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
    tx_rst.write(s.tx_rst_n);
    rx_rst.write(s.rx_rst_n);
    baudrate.write(s.baudrate);
    tx_en.write(s.tx_en);
    rx_en.write(s.rx_en);
    tx_ready.write(s.tx_ready);
    rx_ready.write(s.rx_ready);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    const std::size_t n_cycles = static_cast<std::size_t>(kNumCycles);
    outs.assign(n_cycles, {});
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        record(static_cast<std::size_t>(n - 1));
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    record(n_cycles - 1);

    dump(stim);
    check_contract_view(stim);
    check_enable_dropout(stim);
    check_zero_baudrate(stim);

    std::cout << "[sc] baud_gen M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    outs[index].rx_en = o_rx_en.read();
    outs[index].tx_baud_clk = o_tx_baud_clk.read();
    outs[index].rx_baud_clk = o_rx_baud_clk.read();
    outs[index].tx_state = o_tx_state.read();
    outs[index].rx_state = o_rx_state.read();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " baud_width=" << Params::kBaudWidth << "\n";
    for (const Stim& s : stim) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %d %04llx %d %d %d %d\n",
                    s.tx_rst_n ? 1 : 0, s.rx_rst_n ? 1 : 0,
                    static_cast<unsigned long long>(s.baudrate), s.tx_en ? 1 : 0,
                    s.rx_en ? 1 : 0, s.tx_ready ? 1 : 0, s.rx_ready ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const BaudResponse& r = outs[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d %d\n", r.rx_en ? 1 : 0,
                    r.tx_baud_clk ? 1 : 0, r.rx_baud_clk ? 1 : 0,
                    r.tx_state ? 1 : 0, r.rx_state ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    BaudGenContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      BaudRequest request;
      request.tx_rst_n = s.tx_rst_n;
      request.rx_rst_n = s.rx_rst_n;
      request.baudrate = s.baudrate;
      request.tx_en = s.tx_en;
      request.rx_en = s.rx_en;
      request.tx_ready = s.tx_ready;
      request.rx_ready = s.rx_ready;
      const BaudResponse expected = view.apply(request);
      const BaudResponse& got = outs[static_cast<std::size_t>(n)];
      expect(got.rx_en == expected.rx_en &&
                 got.tx_baud_clk == expected.tx_baud_clk &&
                 got.rx_baud_clk == expected.rx_baud_clk &&
                 got.tx_state == expected.tx_state && got.rx_state == expected.rx_state,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // With the request withdrawn and the peer ready, the sticky enable must drop
  // and no pulse may be produced.
  void check_enable_dropout(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      const BaudResponse& r = outs[static_cast<std::size_t>(n)];
      if (!s.tx_rst_n || s.tx_en || !s.tx_ready) {
        continue;
      }
      expect(!r.tx_state && !r.tx_baud_clk,
             "TX did not drop out at cycle " + std::to_string(n));
      if (!s.rx_rst_n || s.rx_en || !s.rx_ready) {
        continue;
      }
      expect(!r.rx_state && !r.rx_baud_clk,
             "RX did not drop out at cycle " + std::to_string(n));
    }
  }

  // baudrate = 0 makes rx_baudcount 0, so once the RX divider has been cleared
  // it pulses on every enabled cycle instead of every (baudrate+1) cycles. The
  // check is limited to the tail, where the divider was explicitly reset with
  // baudrate already at 0; mid-run a stale counter keeps counting up.
  void check_zero_baudrate(const std::vector<Stim>& stim) {
    int checked = 0;
    for (int n = kMidRun + 5; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (s.baudrate != 0 || !s.rx_rst_n || !s.rx_en) {
        continue;
      }
      ++checked;
      expect(outs[static_cast<std::size_t>(n)].rx_baud_clk,
             "zero baudrate did not pulse every cycle at " + std::to_string(n));
    }
    expect(checked > 0, "stimulus never exercised baudrate = 0");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<BaudResponse> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<BaudRequest> req{"req"};
  sc_core::sc_fifo_in<BaudResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    BaudGenContractView<> view;
    for (int i = 0; i < 20; ++i) {
      BaudRequest request;
      request.baudrate = 2;
      request.tx_en = (i % 4) != 3;
      request.rx_en = true;
      request.tx_ready = (i % 3) == 0;
      request.rx_ready = true;
      req.write(request);
      const BaudResponse got = rsp.read();
      const BaudResponse expected = view.apply(request);
      if (got.tx_baud_clk != expected.tx_baud_clk ||
          got.rx_baud_clk != expected.rx_baud_clk ||
          got.tx_state != expected.tx_state || got.rx_state != expected.rx_state) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] baud_gen M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> tx_rst{"tx_rst"};
  sc_core::sc_signal<bool> rx_rst{"rx_rst"};
  sc_core::sc_signal<std::uint64_t> baudrate{"baudrate"};
  sc_core::sc_signal<bool> tx_en{"tx_en"};
  sc_core::sc_signal<bool> rx_en{"rx_en"};
  sc_core::sc_signal<bool> tx_ready{"tx_ready"};
  sc_core::sc_signal<bool> rx_ready{"rx_ready"};
  sc_core::sc_signal<bool> o_rx_en{"o_rx_en"};
  sc_core::sc_signal<bool> o_tx_baud_clk{"o_tx_baud_clk"};
  sc_core::sc_signal<bool> o_rx_baud_clk{"o_rx_baud_clk"};
  sc_core::sc_signal<bool> o_tx_state{"o_tx_state"};
  sc_core::sc_signal<bool> o_rx_state{"o_rx_state"};

  ScClock clock{"clock"};
  clock.clk(clk);

  BaudGenCycle<> dut{"dut"};
  dut.clk(clk);
  dut.tx_rst(tx_rst);
  dut.rx_rst(rx_rst);
  dut.i_baudrate(baudrate);
  dut.i_tx_en(tx_en);
  dut.i_rx_en(rx_en);
  dut.i_tx_ready(tx_ready);
  dut.i_rx_ready(rx_ready);
  dut.o_rx_en(o_rx_en);
  dut.o_tx_baud_clk(o_tx_baud_clk);
  dut.o_rx_baud_clk(o_rx_baud_clk);
  dut.o_tx_state(o_tx_state);
  dut.o_rx_state(o_rx_state);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.tx_rst(tx_rst);
  driver.rx_rst(rx_rst);
  driver.baudrate(baudrate);
  driver.tx_en(tx_en);
  driver.rx_en(rx_en);
  driver.tx_ready(tx_ready);
  driver.rx_ready(rx_ready);
  driver.o_rx_en(o_rx_en);
  driver.o_tx_baud_clk(o_tx_baud_clk);
  driver.o_rx_baud_clk(o_rx_baud_clk);
  driver.o_tx_state(o_tx_state);
  driver.o_rx_state(o_rx_state);

  sc_core::sc_fifo<BaudRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<BaudResponse> arch_rsp{"arch_rsp", 4};
  BaudGenArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] BAUD_GEN PAIR PASS\n"
                              : "[sc] BAUD_GEN PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
