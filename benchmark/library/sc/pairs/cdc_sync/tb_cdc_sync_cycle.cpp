// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the cdc_sync companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt for the RTL
//      co-simulation;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks the contract property "output is the input delayed by STAGES
//      destination-clock edges" independently of both models.
//
// Cycle convention (shared with tb_cdc_sync_cosim.sv): inputs are driven at a
// clk negedge, registers commit at the next posedge, outputs are recorded at the
// following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "cdc_sync_arch.h"
#include "cdc_sync_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::cdc_sync::CdcSyncArch;
using cbb_sc::cdc_sync::CdcSyncContractView;
using cbb_sc::cdc_sync::CdcSyncCycle;
using cbb_sc::cdc_sync::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kRunCycles = 60;
constexpr int kResetPulse = 2;
constexpr int kDrainCycles = 4;
constexpr int kNumCycles = kResetCycles + kRunCycles + kResetPulse + kDrainCycles;

struct Stim {
  bool rst_n = true;
  bool i_sig = false;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x5EEDu;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }
  int cycle = kResetCycles;
  for (int v = 0; v < kRunCycles; ++v) {
    Stim s;
    s.rst_n = true;
    // Long runs of the same level exercise the "no transition" case.
    s.i_sig = (v % 7) < 4 ? ((v / 7) % 2 == 0) : ((lcg(state) >> 8) & 1u) != 0;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(cycle)].rst_n = false;
    stim[static_cast<std::size_t>(cycle)].i_sig = false;
    ++cycle;
  }
  for (; cycle < kNumCycles; ++cycle) {
    stim[static_cast<std::size_t>(cycle)].rst_n = true;
    stim[static_cast<std::size_t>(cycle)].i_sig = true;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rstn{"rstn"};
  sc_core::sc_out<bool> i_sig{"i_sig"};
  sc_core::sc_in<bool> o_sig_sync{"o_sig_sync"};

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
    rstn.write(s.rst_n);
    i_sig.write(s.i_sig);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), false);
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = o_sig_sync.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = o_sig_sync.read();

    dump(stim);
    check_contract_view(stim);
    check_delay_property(stim);
    check_reset_clears(stim);

    std::cout << "[sc] cdc_sync M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " stages=" << Params::kStages << "\n";
    for (const Stim& s : stim) {
      sf << (s.rst_n ? 1 : 0) << " " << (s.i_sig ? 1 : 0) << "\n";
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      of << (outs[static_cast<std::size_t>(n)] ? 1 : 0) << "\n";
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    CdcSyncContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      bool expected;
      if (!s.rst_n) {
        view.reset();
        expected = false;
      } else {
        expected = view.apply(s.i_sig);
      }
      expect(outs[static_cast<std::size_t>(n)] == expected,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // Independent contract property: no reset for kStages cycles => the output is
  // the input from kStages-1 cycles earlier.
  void check_delay_property(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      bool clean = true;
      for (int d = 0; d < Params::kStages; ++d) {
        const int idx = n - d;
        clean = clean && idx >= 0 && stim[static_cast<std::size_t>(idx)].rst_n;
      }
      if (!clean) {
        continue;
      }
      const bool expected = stim[static_cast<std::size_t>(n - Params::kStages + 1)].i_sig;
      expect(outs[static_cast<std::size_t>(n)] == expected,
             "delay property violated at cycle " + std::to_string(n));
    }
  }

  void check_reset_clears(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (!stim[static_cast<std::size_t>(n)].rst_n) {
        expect(!outs[static_cast<std::size_t>(n)],
               "output not cleared by asynchronous reset at cycle " + std::to_string(n));
      }
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<bool> outs;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<bool> i_sig{"i_sig"};
  sc_core::sc_fifo_in<bool> o_sig_sync{"o_sig_sync"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    CdcSyncContractView<> view;
    const bool bits[] = {false, true, true, false, true, false, false, true};
    for (int i = 0; i < 8; ++i) {
      i_sig.write(bits[i]);
      const bool got = o_sig_sync.read();
      const bool expected = view.apply(bits[i]);
      if (got != expected) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] cdc_sync M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rstn{"rstn"};
  sc_core::sc_signal<bool> i_sig{"i_sig"};
  sc_core::sc_signal<bool> o_sig_sync{"o_sig_sync"};

  ScClock clock{"clock"};
  clock.clk(clk);

  CdcSyncCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rstn(rstn);
  dut.i_sig(i_sig);
  dut.o_sig_sync(o_sig_sync);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rstn(rstn);
  driver.i_sig(i_sig);
  driver.o_sig_sync(o_sig_sync);

  sc_core::sc_fifo<bool> arch_in{"arch_in", 4};
  sc_core::sc_fifo<bool> arch_out{"arch_out", 4};
  CdcSyncArch<> arch{"arch"};
  arch.i_sig(arch_in);
  arch.o_sig_sync(arch_out);
  ArchCheck arch_check{"arch_check"};
  arch_check.i_sig(arch_in);
  arch_check.o_sig_sync(arch_out);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] CDC_SYNC PAIR PASS\n"
                              : "[sc] CDC_SYNC PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
