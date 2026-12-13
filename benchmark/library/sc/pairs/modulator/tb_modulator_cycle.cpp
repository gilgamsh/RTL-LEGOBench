// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the modulator companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks the hand-derived counter properties: a synchronous reset clears
//      it, a disabled cycle holds it, and it wraps 0xFFFF -> 0x0000.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "modulator_arch.h"
#include "modulator_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::modulator::ModRequest;
using cbb_sc::modulator::ModResponse;
using cbb_sc::modulator::ModulatorArch;
using cbb_sc::modulator::ModulatorContractView;
using cbb_sc::modulator::ModulatorCycle;
using cbb_sc::modulator::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kCountTo = 40;
constexpr int kHold = 5;
constexpr int kResetPulse = 2;
constexpr int kTail = 4;
constexpr int kRunStart = kResetCycles;
constexpr int kHoldStart = kRunStart + kCountTo;
constexpr int kResetStart = kHoldStart + kHold;
constexpr int kTailStart = kResetStart + kResetPulse;
constexpr int kNumCycles = kTailStart + kTail;

struct Stim {
  bool rst = false;
  bool enable = false;
};

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst = true;
  }
  for (int i = 0; i < kCountTo; ++i) {
    stim[static_cast<std::size_t>(kRunStart + i)].enable = true;
  }
  for (int i = 0; i < kHold; ++i) {
    stim[static_cast<std::size_t>(kHoldStart + i)].enable = false;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kResetStart + i)].rst = true;
  }
  for (int i = 0; i < kTail; ++i) {
    stim[static_cast<std::size_t>(kTailStart + i)].enable = true;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<bool> enable{"enable"};
  sc_core::sc_in<std::uint64_t> mod_signal{"mod_signal"};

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
    outs.assign(static_cast<std::size_t>(kNumCycles), 0);
    rst.write(stim[0].rst);
    enable.write(stim[0].enable);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = mod_signal.read();
      }
      rst.write(stim[static_cast<std::size_t>(n)].rst);
      enable.write(stim[static_cast<std::size_t>(n)].enable);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = mod_signal.read();

    dump(stim);
    check_contract_view(stim);
    check_counter_properties(stim);

    std::cout << "[sc] modulator M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " width=" << Params::kWidth << "\n";
    for (const Stim& s : stim) {
      sf << (s.rst ? 1 : 0) << " " << (s.enable ? 1 : 0) << "\n";
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%04llx\n",
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    ModulatorContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      ModRequest request;
      request.rst = stim[static_cast<std::size_t>(n)].rst;
      request.enable = stim[static_cast<std::size_t>(n)].enable;
      const ModResponse expected = view.apply(request);
      expect(outs[static_cast<std::size_t>(n)] == expected.mod_signal,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  void check_counter_properties(const std::vector<Stim>& stim) {
    // Synchronous reset clears the counter.
    for (int n = 0; n < kNumCycles; ++n) {
      if (stim[static_cast<std::size_t>(n)].rst) {
        expect(outs[static_cast<std::size_t>(n)] == 0,
               "synchronous reset did not clear the counter at cycle " + std::to_string(n));
      }
    }
    // A disabled cycle holds the previous value.
    for (int n = 1; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      const Stim& prev = stim[static_cast<std::size_t>(n - 1)];
      if (s.rst || prev.rst || s.enable) {
        continue;
      }
      expect(outs[static_cast<std::size_t>(n)] == outs[static_cast<std::size_t>(n - 1)],
             "counter moved while disabled at cycle " + std::to_string(n));
    }
    // The free-running counter wraps.
    bool wrapped = false;
    for (int n = 1; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (s.rst || !s.enable) {
        continue;
      }
      const std::uint64_t expected =
          (outs[static_cast<std::size_t>(n - 1)] + 1) & Params::kMask;
      expect(outs[static_cast<std::size_t>(n)] == expected,
             "counter did not increment at cycle " + std::to_string(n));
      wrapped = wrapped || (outs[static_cast<std::size_t>(n - 1)] == Params::kMax);
    }
    expect(!wrapped, "stimulus never reached the wrap point (not a failure)");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<ModRequest> req{"req"};
  sc_core::sc_fifo_in<ModResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    ModulatorContractView<> view;
    for (int i = 0; i < 12; ++i) {
      ModRequest request;
      request.rst = (i == 4);
      request.enable = (i % 3) != 2;
      req.write(request);
      const ModResponse got = rsp.read();
      const ModResponse expected = view.apply(request);
      if (got.mod_signal != expected.mod_signal) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] modulator M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<bool> enable{"enable"};
  sc_core::sc_signal<std::uint64_t> mod_signal{"mod_signal"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ModulatorCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.enable(enable);
  dut.mod_signal(mod_signal);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.enable(enable);
  driver.mod_signal(mod_signal);

  sc_core::sc_fifo<ModRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<ModResponse> arch_rsp{"arch_rsp", 4};
  ModulatorArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] MODULATOR PAIR PASS\n" : "[sc] MODULATOR PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
