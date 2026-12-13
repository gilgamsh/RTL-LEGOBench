// SPDX-License-Identifier: MIT
//
// Testbench for the gcd_datapath_5 companion pair.
//
//   1. drives a state/operand sweep (load, subtract, latch, zero operands) into
//      the M_P companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract step view cycle by cycle;
//   3. exercises the M_A wrapper end to end.
//
// Cycle convention (shared with tb_gcd_datapath_5_cosim.sv): inputs are driven
// at a clk negedge, registers commit at the next posedge, outputs are recorded
// at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "gcd_datapath_5_arch.h"
#include "gcd_datapath_5_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::gcd_datapath_5::Datapath5ContractView;
using cbb_sc::gcd_datapath_5::DpRequest;
using cbb_sc::gcd_datapath_5::DpResponse;
using cbb_sc::gcd_datapath_5::GcdDatapath5Arch;
using cbb_sc::gcd_datapath_5::GcdDatapath5Cycle;
using cbb_sc::gcd_datapath_5::kS0;
using cbb_sc::gcd_datapath_5::kS1;
using cbb_sc::gcd_datapath_5::kS2;
using cbb_sc::gcd_datapath_5::kS3;
using cbb_sc::gcd_datapath_5::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kMidReset = 2;
constexpr int kDrain = 2;

struct Stim {
  bool rst = false;
  std::uint8_t state = kS0;
  std::uint64_t a = 0;
  std::uint64_t b = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

// Structured vectors first (a real subtractive reduction, zero operands,
// full-scale operands), then pseudo-random state/operand pairs.
std::vector<Stim> build_stimulus(int& n_cycles) {
  std::vector<Stim> stim;
  const std::uint8_t seq[] = {kS0, kS2, kS3, kS2, kS3, kS2, kS1, kS0, kS1,
                              kS2, kS3, kS1};
  const std::uint64_t ops[][2] = {{12, 18}, {255, 1}, {100, 75}, {0, 0},
                                  {0, 7},   {7, 0},  {255, 255}, {1, 255}};
  for (const auto& op : ops) {
    for (std::uint8_t s : seq) {
      Stim v;
      v.state = s;
      v.a = op[0];
      v.b = op[1];
      stim.push_back(v);
    }
  }
  std::uint32_t state = 0xBEEFu;
  for (int i = 0; i < 32; ++i) {
    Stim v;
    v.state = static_cast<std::uint8_t>(lcg(state) & 0x3u);
    v.a = lcg(state) & Params::kMask;
    v.b = lcg(state) & Params::kMask;
    stim.push_back(v);
  }

  std::vector<Stim> full(static_cast<std::size_t>(kResetCycles), Stim{});
  for (int i = 0; i < kResetCycles; ++i) {
    full[static_cast<std::size_t>(i)].rst = true;
  }
  for (const Stim& v : stim) {
    full.push_back(v);
  }
  for (int i = 0; i < kMidReset; ++i) {
    Stim v;
    v.rst = true;
    full.push_back(v);
  }
  for (int i = 0; i < kDrain; ++i) {
    full.push_back(Stim{});
  }
  n_cycles = static_cast<int>(full.size());
  return full;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<std::uint8_t> state{"state"};
  sc_core::sc_out<std::uint64_t> a{"a"};
  sc_core::sc_out<std::uint64_t> b{"b"};
  sc_core::sc_in<bool> equal{"equal"};
  sc_core::sc_in<bool> greater_than{"greater_than"};
  sc_core::sc_in<std::uint64_t> out{"out"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;
  int n_cycles = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void run() {
    stim_ = build_stimulus(n_cycles);
    expected_.assign(stim_.size(), DpResponse{});
    outs_.assign(stim_.size(), 0);
    equals_.assign(stim_.size(), false);
    gts_.assign(stim_.size(), false);

    typename Datapath5ContractView<>::StepView view;
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const Stim& s = stim_[n];
      expected_[n] = view.step(s.rst, s.state, s.a, s.b);
    }

    drive(stim_[0]);
    for (std::size_t n = 1; n < stim_.size(); ++n) {
      wait(clk.negedge_event());
      record(n - 1);
      drive(stim_[n]);
    }
    wait(clk.negedge_event());
    record(stim_.size() - 1);

    dump();
    check_contract_view();
    std::cout << "[sc] gcd_datapath_5 M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    rst.write(s.rst);
    state.write(s.state);
    a.write(s.a);
    b.write(s.b);
  }

  void record(std::size_t index) {
    outs_[index] = out.read();
    equals_[index] = equal.read();
    gts_[index] = greater_than.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << n_cycles << " width=" << Params::kWidth << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %x %02llx %02llx\n", s.rst ? 1 : 0,
                    static_cast<unsigned>(s.state),
                    static_cast<unsigned long long>(s.a),
                    static_cast<unsigned long long>(s.b));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << n_cycles << "\n";
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %02llx\n", equals_[n] ? 1 : 0,
                    gts_[n] ? 1 : 0,
                    static_cast<unsigned long long>(outs_[n]));
      of << line;
    }
  }

  void check_contract_view() {
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const DpResponse& e = expected_[n];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(equals_[n] == e.equal, "M_A/M_P equal mismatch" + tag);
      expect(gts_[n] == e.greater_than, "M_A/M_P greater_than mismatch" + tag);
      expect(outs_[n] == e.out, "M_A/M_P out mismatch" + tag);
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<DpResponse> expected_;
  std::vector<std::uint64_t> outs_;
  std::vector<bool> equals_;
  std::vector<bool> gts_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<DpRequest> req{"req"};
  sc_core::sc_fifo_in<DpResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    typename Datapath5ContractView<>::StepView view;
    const std::uint8_t seq[] = {kS0, kS2, kS3, kS1};
    for (int i = 0; i < 12; ++i) {
      DpRequest request;
      request.state = seq[i % 4];
      request.a = static_cast<std::uint64_t>(i * 17);
      request.b = static_cast<std::uint64_t>(i * 5 + 3);
      req.write(request);
      const DpResponse got = rsp.read();
      const DpResponse expected =
          view.step(false, request.state, request.a, request.b);
      if (got.equal != expected.equal || got.greater_than != expected.greater_than ||
          got.out != expected.out) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] gcd_datapath_5 M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<std::uint8_t> state{"state"};
  sc_core::sc_signal<std::uint64_t> a{"a"};
  sc_core::sc_signal<std::uint64_t> b{"b"};
  sc_core::sc_signal<bool> equal{"equal"};
  sc_core::sc_signal<bool> greater_than{"greater_than"};
  sc_core::sc_signal<std::uint64_t> out{"out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  GcdDatapath5Cycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.a(a);
  dut.b(b);
  dut.controlpath_state(state);
  dut.equal(equal);
  dut.greater_than(greater_than);
  dut.out(out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.state(state);
  driver.a(a);
  driver.b(b);
  driver.equal(equal);
  driver.greater_than(greater_than);
  driver.out(out);

  sc_core::sc_fifo<DpRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<DpResponse> arch_rsp{"arch_rsp", 4};
  GcdDatapath5Arch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] GCD_DATAPATH_5 PAIR PASS\n"
                              : "[sc] GCD_DATAPATH_5 PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
