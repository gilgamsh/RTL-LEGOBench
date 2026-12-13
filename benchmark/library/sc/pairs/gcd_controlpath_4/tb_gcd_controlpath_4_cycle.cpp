// SPDX-License-Identifier: MIT
//
// Testbench for the gcd_controlpath_4 companion pair.
//
//   1. drives an exhaustive sweep of the (go, equal) transition table into the
//      M_P companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract transition table step by step;
//   3. exercises the M_A wrapper end to end.
//
// Cycle convention (shared with tb_gcd_controlpath_4_cosim.sv): inputs are
// driven at a clk negedge, registers commit at the next posedge, outputs are
// recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "gcd_controlpath_4_arch.h"
#include "gcd_controlpath_4_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::gcd_controlpath_4::CtrlContractView;
using cbb_sc::gcd_controlpath_4::CtrlRequest;
using cbb_sc::gcd_controlpath_4::CtrlResponse;
using cbb_sc::gcd_controlpath_4::GcdControlpath4Arch;
using cbb_sc::gcd_controlpath_4::GcdControlpath4Cycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 2;
constexpr int kNumVectors = 8;    // every (go, equal, greater_than) triple
constexpr int kMidReset = 2;      // synchronous reset pulse in the middle
constexpr int kDrain = 4;
constexpr int kNumCycles =
    kResetCycles + kHoldCycles * kNumVectors + kMidReset + kDrain;

struct Stim {
  bool rst = false;
  bool go = false;
  bool equal = false;
  bool greater_than = false;
};

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<bool> go{"go"};
  sc_core::sc_out<bool> equal{"equal"};
  sc_core::sc_out<bool> greater_than{"greater_than"};
  sc_core::sc_in<std::uint8_t> controlpath_state{"controlpath_state"};
  sc_core::sc_in<bool> done{"done"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  // The stimulus and the M_A expectation are both produced by stepping the
  // contract view once per cycle, exactly as M_P is stepped by the clock.
  void build() {
    stim_.assign(static_cast<std::size_t>(kNumCycles), Stim{});
    expected_.assign(static_cast<std::size_t>(kNumCycles), CtrlResponse{});
    int cycle = 0;
    for (int i = 0; i < kResetCycles; ++i) {
      stim_[static_cast<std::size_t>(cycle++)].rst = true;
    }
    for (int v = 0; v < kNumVectors; ++v) {
      for (int h = 0; h < kHoldCycles; ++h) {
        Stim& s = stim_[static_cast<std::size_t>(cycle++)];
        s.go = (v >> 2) & 1;
        s.equal = (v >> 1) & 1;
        s.greater_than = v & 1;
      }
    }
    for (int i = 0; i < kMidReset; ++i) {
      stim_[static_cast<std::size_t>(cycle++)].rst = true;
    }
    ++cycle;  // one idle cycle with the reset released
    while (cycle < kNumCycles) {
      ++cycle;
    }
    typename CtrlContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      expected_[static_cast<std::size_t>(n)] =
          view.step(s.rst, s.go, s.equal, s.greater_than);
    }
  }

  void run() {
    build();
    outs_.assign(static_cast<std::size_t>(kNumCycles), 0);
    dones_.assign(static_cast<std::size_t>(kNumCycles), false);

    drive(stim_[0]);
    for (int n = 1; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      record(static_cast<std::size_t>(n - 1));
      drive(stim_[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump();
    check_contract_view();
    std::cout << "[sc] gcd_controlpath_4 M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    rst.write(s.rst);
    go.write(s.go);
    equal.write(s.equal);
    greater_than.write(s.greater_than);
    ++cycle_;
  }

  void record(std::size_t index) {
    outs_[index] = controlpath_state.read();
    dones_[index] = done.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << "\n";
    for (const Stim& s : stim_) {
      char line[32];
      std::snprintf(line, sizeof(line), "%d %d %d %d\n", s.rst ? 1 : 0,
                    s.go ? 1 : 0, s.equal ? 1 : 0, s.greater_than ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%x %d\n",
                    outs_[static_cast<std::size_t>(n)],
                    dones_[static_cast<std::size_t>(n)] ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const CtrlResponse& e = expected_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(outs_[static_cast<std::size_t>(n)] == e.state,
             "M_A/M_P state mismatch" + tag);
      expect(dones_[static_cast<std::size_t>(n)] == e.done,
             "M_A/M_P done mismatch" + tag);
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  int cycle_ = 0;
  std::vector<Stim> stim_;
  std::vector<CtrlResponse> expected_;
  std::vector<std::uint8_t> outs_;
  std::vector<bool> dones_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<CtrlRequest> req{"req"};
  sc_core::sc_fifo_in<CtrlResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    typename CtrlContractView<>::StepView view;
    for (int i = 0; i < kNumVectors; ++i) {
      CtrlRequest request;
      request.go = ((i >> 2) & 1) != 0;
      request.equal = ((i >> 1) & 1) != 0;
      request.greater_than = (i & 1) != 0;
      req.write(request);
      const CtrlResponse got = rsp.read();
      const CtrlResponse expected =
          view.step(false, request.go, request.equal, request.greater_than);
      if (got.state != expected.state || got.done != expected.done) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] gcd_controlpath_4 M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<bool> go{"go"};
  sc_core::sc_signal<bool> equal{"equal"};
  sc_core::sc_signal<bool> greater_than{"greater_than"};
  sc_core::sc_signal<std::uint8_t> controlpath_state{"controlpath_state"};
  sc_core::sc_signal<bool> done{"done"};

  ScClock clock{"clock"};
  clock.clk(clk);

  GcdControlpath4Cycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.go(go);
  dut.equal(equal);
  dut.greater_than(greater_than);
  dut.controlpath_state(controlpath_state);
  dut.done(done);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.go(go);
  driver.equal(equal);
  driver.greater_than(greater_than);
  driver.controlpath_state(controlpath_state);
  driver.done(done);

  sc_core::sc_fifo<CtrlRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<CtrlResponse> arch_rsp{"arch_rsp", 4};
  GcdControlpath4Arch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] GCD_CONTROLPATH_4 PAIR PASS\n"
                              : "[sc] GCD_CONTROLPATH_4 PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
