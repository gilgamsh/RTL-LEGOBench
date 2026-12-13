// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the areset_sync companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view;
//   3. re-checks the reset-synchronizer contract property: assert is
//      asynchronous (visible on the very next sample), de-assert takes STAGES
//      destination-clock edges.
#include <systemc>

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "areset_sync_arch.h"
#include "areset_sync_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::areset_sync::AresetSyncArch;
using cbb_sc::areset_sync::AresetSyncContractView;
using cbb_sc::areset_sync::AresetSyncCycle;
using cbb_sc::areset_sync::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kNumCycles = 80;

struct Stim {
  bool i_rst_async = false;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0xAB1Eu;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].i_rst_async = false;  // reset asserted
  }
  for (int n = kResetCycles; n < kNumCycles; ++n) {
    // Long held levels plus isolated one-cycle pulses.
    stim[static_cast<std::size_t>(n)].i_rst_async = ((lcg(state) >> 7) & 3u) != 0;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> i_rst_async{"i_rst_async"};
  sc_core::sc_in<bool> o_rst_sync{"o_rst_sync"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), false);
    i_rst_async.write(stim[0].i_rst_async);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = o_rst_sync.read();
      }
      i_rst_async.write(stim[static_cast<std::size_t>(n)].i_rst_async);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = o_rst_sync.read();

    dump(stim);
    check_contract_view(stim);
    check_async_assert(stim);

    std::cout << "[sc] areset_sync M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " stages=" << Params::kStages
       << " rst_pol=" << Params::kRstPol << "\n";
    for (const Stim& s : stim) {
      sf << (s.i_rst_async ? 1 : 0) << "\n";
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      of << (outs[static_cast<std::size_t>(n)] ? 1 : 0) << "\n";
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    AresetSyncContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      const bool expected = view.apply(stim[static_cast<std::size_t>(n)].i_rst_async);
      expect(outs[static_cast<std::size_t>(n)] == expected,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // While the input reset is asserted the output must be asserted on the very
  // next sample; that is the asynchronous half of the contract.
  void check_async_assert(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (!stim[static_cast<std::size_t>(n)].i_rst_async) {
        expect(outs[static_cast<std::size_t>(n)] == (Params::kRstPol != 0),
               "output not asserted asynchronously at cycle " + std::to_string(n));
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

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<bool> i_rst_async{"i_rst_async"};
  sc_core::sc_fifo_in<bool> o_rst_sync{"o_rst_sync"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    AresetSyncContractView<> view;
    const bool bits[] = {false, false, true, true, true, false, true, true};
    for (int i = 0; i < 8; ++i) {
      i_rst_async.write(bits[i]);
      const bool got = o_rst_sync.read();
      const bool expected = view.apply(bits[i]);
      if (got != expected) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] areset_sync M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> i_rst_async{"i_rst_async"};
  sc_core::sc_signal<bool> o_rst_sync{"o_rst_sync"};

  ScClock clock{"clock"};
  clock.clk(clk);

  AresetSyncCycle<> dut{"dut"};
  dut.clk(clk);
  dut.i_rst_async(i_rst_async);
  dut.o_rst_sync(o_rst_sync);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_rst_async(i_rst_async);
  driver.o_rst_sync(o_rst_sync);

  sc_core::sc_fifo<bool> arch_in{"arch_in", 4};
  sc_core::sc_fifo<bool> arch_out{"arch_out", 4};
  AresetSyncArch<> arch{"arch"};
  arch.i_rst_async(arch_in);
  arch.o_rst_sync(arch_out);
  ArchCheck arch_check{"arch_check"};
  arch_check.i_rst_async(arch_in);
  arch_check.o_rst_sync(arch_out);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] ARESET_SYNC PAIR PASS\n"
                              : "[sc] ARESET_SYNC PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
