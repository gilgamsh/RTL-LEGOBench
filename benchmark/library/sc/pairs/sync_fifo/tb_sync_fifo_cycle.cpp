// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the sync_fifo companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks a hand-scripted fill/drain sequence against the expected FIFO
//      order, including the full and empty flags.
//
// Cycle convention (shared with tb_sync_fifo_cosim.sv): inputs are driven at a
// clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "sync_fifo_arch.h"
#include "sync_fifo_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::sync_fifo::FifoRequest;
using cbb_sc::sync_fifo::FifoResponse;
using cbb_sc::sync_fifo::Params;
using cbb_sc::sync_fifo::SyncFifoArch;
using cbb_sc::sync_fifo::SyncFifoContractView;
using cbb_sc::sync_fifo::SyncFifoCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kFillStart = kResetCycles;              // 8 pushes
constexpr int kDrainStart = kFillStart + Params::kDepth;
constexpr int kRandomStart = kDrainStart + Params::kDepth;
constexpr int kRandom = 90;
constexpr int kResetPulse = 2;
constexpr int kDrainTail = 3;
constexpr int kNumCycles = kRandomStart + kRandom + kResetPulse + kDrainTail;

struct Stim {
  bool reset = false;
  bool push = false;
  std::uint64_t push_data = 0;
  bool pop = false;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0xF1F0u;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].reset = true;
  }
  for (int i = 0; i < Params::kDepth; ++i) {
    Stim s;
    s.push = true;
    s.push_data = 0x11u + static_cast<unsigned>(i);
    stim[static_cast<std::size_t>(kFillStart + i)] = s;
  }
  for (int i = 0; i < Params::kDepth; ++i) {
    stim[static_cast<std::size_t>(kDrainStart + i)].pop = true;
  }
  for (int n = kRandomStart; n < kRandomStart + kRandom; ++n) {
    Stim s;
    s.push = (lcg(state) % 3u) != 0;
    s.push_data = lcg(state) & Params::kDataMask;
    s.pop = (lcg(state) % 4u) != 0;
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kRandomStart + kRandom + i)].reset = true;
  }
  for (int i = 0; i < kDrainTail; ++i) {
    stim[static_cast<std::size_t>(kRandomStart + kRandom + kResetPulse + i)].push = true;
    stim[static_cast<std::size_t>(kRandomStart + kRandom + kResetPulse + i)].push_data =
        static_cast<std::uint64_t>(i);
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<bool> push{"push"};
  sc_core::sc_out<std::uint64_t> push_data{"push_data"};
  sc_core::sc_out<bool> pop{"pop"};
  sc_core::sc_in<std::uint64_t> pop_data{"pop_data"};
  sc_core::sc_in<bool> full{"full"};
  sc_core::sc_in<bool> empty{"empty"};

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
    reset.write(s.reset);
    push.write(s.push);
    push_data.write(s.push_data);
    pop.write(s.pop);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), 0);
    fulls.assign(static_cast<std::size_t>(kNumCycles), false);
    empties.assign(static_cast<std::size_t>(kNumCycles), false);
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
    check_scripted_sequence();
    check_reset_clears();

    std::cout << "[sc] sync_fifo M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    outs[index] = pop_data.read();
    fulls[index] = full.read();
    empties[index] = empty.read();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " depth=" << Params::kDepth
       << " data_w=" << Params::kDataW << " ptr_w=" << Params::kPtrW << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %02llx %d\n", s.reset ? 1 : 0,
                    s.push ? 1 : 0, static_cast<unsigned long long>(s.push_data),
                    s.pop ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%02llx %d %d\n",
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]),
                    fulls[static_cast<std::size_t>(n)] ? 1 : 0,
                    empties[static_cast<std::size_t>(n)] ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    SyncFifoContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (s.reset) {
        view = SyncFifoContractView<>();
      }
      FifoRequest request;
      request.push = s.push;
      request.push_data = s.push_data;
      request.pop = s.pop;
      const FifoResponse expected = view.apply(request);
      expect(outs[static_cast<std::size_t>(n)] == expected.pop_data,
             "M_A/M_P pop_data mismatch at cycle " + std::to_string(n));
      expect(fulls[static_cast<std::size_t>(n)] == expected.full,
             "M_A/M_P full mismatch at cycle " + std::to_string(n));
      expect(empties[static_cast<std::size_t>(n)] == expected.empty,
             "M_A/M_P empty mismatch at cycle " + std::to_string(n));
    }
  }

  // Hand-scripted: kDepth pushes of 0x11.. fill the FIFO, then kDepth pops must
  // walk the words back out in order, and the flags must follow.
  void check_scripted_sequence() {
    expect(empties[static_cast<std::size_t>(kFillStart - 1)],
           "FIFO not empty before the fill burst");
    for (int i = 0; i < Params::kDepth; ++i) {
      const int n = kFillStart + i;
      expect(!empties[static_cast<std::size_t>(n)],
             "FIFO empty during the fill burst at cycle " + std::to_string(n));
      expect(fulls[static_cast<std::size_t>(n)] == (i == Params::kDepth - 1),
             "full flag wrong during fill at cycle " + std::to_string(n));
      expect(outs[static_cast<std::size_t>(n)] == 0x11u,
             "head word wrong during fill at cycle " + std::to_string(n));
    }
    // The read port is combinational off rd_ptr, so a pop makes the *next*
    // word visible immediately; the head walks the ring in order.
    for (int i = 0; i < Params::kDepth; ++i) {
      const int n = kDrainStart + i;
      const std::uint64_t expected =
          0x11u + static_cast<unsigned>((i + 1) % Params::kDepth);
      expect(outs[static_cast<std::size_t>(n)] == expected,
             "FIFO order wrong at cycle " + std::to_string(n));
    }
    expect(empties[static_cast<std::size_t>(kDrainStart + Params::kDepth - 1)],
           "FIFO not empty after the drain burst");
  }

  void check_reset_clears() {
    for (int n = 0; n < kNumCycles; ++n) {
      if (!fulls[static_cast<std::size_t>(n)]) {
        continue;
      }
      expect(empties[static_cast<std::size_t>(n)] == false,
             "full and empty asserted together at cycle " + std::to_string(n));
    }
    const int last_reset = kRandomStart + kRandom + kResetPulse - 1;
    expect(empties[static_cast<std::size_t>(last_reset)],
           "asynchronous reset did not empty the FIFO");
    expect(outs[static_cast<std::size_t>(last_reset)] == 0x00u,
           "asynchronous reset did not clear the read word");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs;
  std::vector<bool> fulls;
  std::vector<bool> empties;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<FifoRequest> req{"req"};
  sc_core::sc_fifo_in<FifoResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    SyncFifoContractView<> view;
    for (int i = 0; i < 8; ++i) {
      FifoRequest request;
      request.push = true;
      request.push_data = static_cast<std::uint64_t>(i);
      req.write(request);
      const FifoResponse got = rsp.read();
      const FifoResponse expected = view.apply(request);
      if (got.pop_data != expected.pop_data || got.full != expected.full ||
          got.empty != expected.empty) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] sync_fifo M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> push{"push"};
  sc_core::sc_signal<std::uint64_t> push_data{"push_data"};
  sc_core::sc_signal<bool> pop{"pop"};
  sc_core::sc_signal<std::uint64_t> pop_data{"pop_data"};
  sc_core::sc_signal<bool> full{"full"};
  sc_core::sc_signal<bool> empty{"empty"};

  ScClock clock{"clock"};
  clock.clk(clk);

  SyncFifoCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.push_i(push);
  dut.push_data_i(push_data);
  dut.pop_i(pop);
  dut.pop_data_o(pop_data);
  dut.full_o(full);
  dut.empty_o(empty);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.push(push);
  driver.push_data(push_data);
  driver.pop(pop);
  driver.pop_data(pop_data);
  driver.full(full);
  driver.empty(empty);

  sc_core::sc_fifo<FifoRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<FifoResponse> arch_rsp{"arch_rsp", 4};
  SyncFifoArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] SYNC_FIFO PAIR PASS\n"
                              : "[sc] SYNC_FIFO PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
