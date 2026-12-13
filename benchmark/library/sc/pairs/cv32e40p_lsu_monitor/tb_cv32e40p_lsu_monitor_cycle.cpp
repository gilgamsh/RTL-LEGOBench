// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the cv32e40p_lsu_monitor companion pair.
//   1. drives reset, load/store, misaligned, atomic, stall and idle vectors,
//      dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on every cycle;
//   3. re-checks the hand-derived counting rule with an independent counter
//      model driven by the same stimulus.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "cv32e40p_lsu_monitor_arch.h"
#include "cv32e40p_lsu_monitor_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::cv32e40p_lsu_monitor::LsuMonitorArch;
using cbb_sc::cv32e40p_lsu_monitor::LsuMonitorContractView;
using cbb_sc::cv32e40p_lsu_monitor::LsuMonitorCycle;
using cbb_sc::cv32e40p_lsu_monitor::LsuRequest;
using cbb_sc::cv32e40p_lsu_monitor::LsuResponse;
using cbb_sc::cv32e40p_lsu_monitor::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kScripted = 24;
constexpr int kRandom = 60;
constexpr int kResetPulse = 2;
constexpr int kDrain = 3;
constexpr int kScriptStart = kResetCycles;
constexpr int kRandomStart = kScriptStart + kScripted;
constexpr int kPulseStart = kRandomStart + kRandom;
constexpr int kNumCycles = kPulseStart + kResetPulse + kDrain;

struct Stim {
  bool rst_n = true;
  bool req = false;
  bool we = false;
  bool misaligned = false;
  std::uint64_t atop = 0;
  bool gnt = true;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }
  // Scripted sweep: every event class, including an idle cycle and a request
  // that is not granted.
  int n = kScriptStart;
  for (int i = 0; i < kScripted; ++i, ++n) {
    Stim s;
    s.req = (i % 4) != 3;             // idle every fourth cycle
    s.we = (i % 2) == 0;
    s.misaligned = (i % 5) == 2;
    s.atop = (i % 3) == 1 ? 0x1u : 0x0u;
    s.gnt = (i % 7) != 6;
    stim[static_cast<std::size_t>(n)] = s;
  }
  std::uint32_t state = 0x150Au;
  for (; n < kPulseStart; ++n) {
    Stim s;
    s.req = ((lcg(state) >> 3) & 1u) != 0;
    s.we = ((lcg(state) >> 4) & 1u) != 0;
    s.misaligned = ((lcg(state) >> 5) & 1u) != 0;
    s.atop = (lcg(state) % 5u) == 0 ? 0x21u : 0u;
    s.gnt = ((lcg(state) >> 6) & 1u) != 0;
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kPulseStart + i)].rst_n = false;
  }
  for (int i = 0; i < kDrain; ++i) {
    stim[static_cast<std::size_t>(kPulseStart + kResetPulse + i)].req = true;
    stim[static_cast<std::size_t>(kPulseStart + kResetPulse + i)].we = true;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> data_req{"data_req"};
  sc_core::sc_out<bool> data_we{"data_we"};
  sc_core::sc_out<bool> data_misaligned{"data_misaligned"};
  sc_core::sc_out<std::uint64_t> data_atop{"data_atop"};
  sc_core::sc_out<bool> data_gnt{"data_gnt"};
  sc_core::sc_in<std::uint64_t> store_count{"store_count"};
  sc_core::sc_in<std::uint64_t> load_count{"load_count"};
  sc_core::sc_in<std::uint64_t> misaligned_count{"misaligned_count"};
  sc_core::sc_in<std::uint64_t> atomic_count{"atomic_count"};
  sc_core::sc_in<std::uint64_t> stall_count{"stall_count"};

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
    rst_n.write(s.rst_n);
    data_req.write(s.req);
    data_we.write(s.we);
    data_misaligned.write(s.misaligned);
    data_atop.write(s.atop);
    data_gnt.write(s.gnt);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), {});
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
    check_reference_model(stim);

    std::cout << "[sc] cv32e40p_lsu_monitor M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    outs[index].store = store_count.read();
    outs[index].load = load_count.read();
    outs[index].misaligned = misaligned_count.read();
    outs[index].atomic = atomic_count.read();
    outs[index].stall = stall_count.read();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " counter_width=" << Params::kCounterWidth
       << " atop_width=" << Params::kAtopWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d %02llx %d\n", s.rst_n ? 1 : 0,
                    s.req ? 1 : 0, s.we ? 1 : 0, s.misaligned ? 1 : 0,
                    static_cast<unsigned long long>(s.atop), s.gnt ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const Out& o = outs[static_cast<std::size_t>(n)];
      char line[96];
      std::snprintf(line, sizeof(line), "%04llx %04llx %04llx %04llx %04llx\n",
                    static_cast<unsigned long long>(o.store),
                    static_cast<unsigned long long>(o.load),
                    static_cast<unsigned long long>(o.misaligned),
                    static_cast<unsigned long long>(o.atomic),
                    static_cast<unsigned long long>(o.stall));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    LsuMonitorContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      LsuRequest request;
      request.rst_n = s.rst_n;
      request.data_req = s.req;
      request.data_we = s.we;
      request.data_misaligned = s.misaligned;
      request.data_atop = s.atop;
      request.data_gnt = s.gnt;
      const LsuResponse expected = view.apply(request);
      const Out& got = outs[static_cast<std::size_t>(n)];
      expect(got.store == expected.store_count && got.load == expected.load_count &&
                 got.misaligned == expected.misaligned_count &&
                 got.atomic == expected.atomic_count && got.stall == expected.stall_count,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // Independent reference: a plain event tally over the stimulus, with no
  // shared code with either model.
  void check_reference_model(const std::vector<Stim>& stim) {
    std::uint64_t store = 0;
    std::uint64_t load = 0;
    std::uint64_t misaligned = 0;
    std::uint64_t atomic = 0;
    std::uint64_t stall = 0;
    bool saw_store = false, saw_load = false, saw_mis = false;
    bool saw_atom = false, saw_stall = false;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (!s.rst_n) {
        store = load = misaligned = atomic = stall = 0;
      } else if (s.req) {
        store += s.we ? 1 : 0;
        load += s.we ? 0 : 1;
        misaligned += s.misaligned ? 1 : 0;
        atomic += s.atop != 0 ? 1 : 0;
        stall += s.gnt ? 0 : 1;
        saw_store = saw_store || s.we;
        saw_load = saw_load || !s.we;
        saw_mis = saw_mis || s.misaligned;
        saw_atom = saw_atom || s.atop != 0;
        saw_stall = saw_stall || !s.gnt;
      }
      const Out& got = outs[static_cast<std::size_t>(n)];
      const std::uint64_t mask = Params::kCounterMask;
      expect(got.store == (store & mask) && got.load == (load & mask) &&
                 got.misaligned == (misaligned & mask) &&
                 got.atomic == (atomic & mask) && got.stall == (stall & mask),
             "reference counter mismatch at cycle " + std::to_string(n));
    }
    expect(saw_store && saw_load && saw_mis && saw_atom && saw_stall,
           "stimulus did not exercise every counter");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  struct Out {
    std::uint64_t store = 0;
    std::uint64_t load = 0;
    std::uint64_t misaligned = 0;
    std::uint64_t atomic = 0;
    std::uint64_t stall = 0;
  };
  std::vector<Out> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<LsuRequest> req{"req"};
  sc_core::sc_fifo_in<LsuResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    LsuMonitorContractView<> view;
    for (int i = 0; i < 20; ++i) {
      LsuRequest request;
      request.rst_n = (i != 5);
      request.data_req = (i % 3) != 2;
      request.data_we = (i % 2) == 0;
      request.data_misaligned = (i % 4) == 1;
      request.data_atop = (i % 6) == 3 ? 0x1Fu : 0u;
      request.data_gnt = (i % 5) != 4;
      req.write(request);
      const LsuResponse got = rsp.read();
      const LsuResponse expected = view.apply(request);
      if (got.store_count != expected.store_count || got.load_count != expected.load_count ||
          got.misaligned_count != expected.misaligned_count ||
          got.atomic_count != expected.atomic_count ||
          got.stall_count != expected.stall_count) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] cv32e40p_lsu_monitor M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> data_req{"data_req"};
  sc_core::sc_signal<bool> data_we{"data_we"};
  sc_core::sc_signal<bool> data_misaligned{"data_misaligned"};
  sc_core::sc_signal<std::uint64_t> data_atop{"data_atop"};
  sc_core::sc_signal<bool> data_gnt{"data_gnt"};
  sc_core::sc_signal<std::uint64_t> store_count{"store_count"};
  sc_core::sc_signal<std::uint64_t> load_count{"load_count"};
  sc_core::sc_signal<std::uint64_t> misaligned_count{"misaligned_count"};
  sc_core::sc_signal<std::uint64_t> atomic_count{"atomic_count"};
  sc_core::sc_signal<std::uint64_t> stall_count{"stall_count"};

  ScClock clock{"clock"};
  clock.clk(clk);

  LsuMonitorCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst_n(rst_n);
  dut.data_req_ex_i(data_req);
  dut.data_we_ex_i(data_we);
  dut.data_misaligned_ex_i(data_misaligned);
  dut.data_atop_ex_i(data_atop);
  dut.data_gnt_i(data_gnt);
  dut.store_count(store_count);
  dut.load_count(load_count);
  dut.misaligned_count(misaligned_count);
  dut.atomic_count(atomic_count);
  dut.stall_count(stall_count);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.data_req(data_req);
  driver.data_we(data_we);
  driver.data_misaligned(data_misaligned);
  driver.data_atop(data_atop);
  driver.data_gnt(data_gnt);
  driver.store_count(store_count);
  driver.load_count(load_count);
  driver.misaligned_count(misaligned_count);
  driver.atomic_count(atomic_count);
  driver.stall_count(stall_count);

  sc_core::sc_fifo<LsuRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<LsuResponse> arch_rsp{"arch_rsp", 4};
  LsuMonitorArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] CV32E40P_LSU_MONITOR PAIR PASS\n"
                              : "[sc] CV32E40P_LSU_MONITOR PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
