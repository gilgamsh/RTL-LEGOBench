// SPDX-License-Identifier: MIT
//
// Testbench for the gcd_top_2 companion pair.
//
//   1. drives a deterministic `go`-triggered stimulus into the M_P companion,
//      writing build/stim.txt (inputs per cycle) and build/sc_out.txt (M_P
//      outputs per cycle) for the RTL co-simulation to consume;
//   2. checks M_P against the M_A contract view (GCD value + architectural
//      latency) on the same transactions;
//   3. exercises the M_A wrapper end to end.
//
// Cycle convention (shared with tb_gcd_top_2_cosim.sv): inputs are driven at a
// clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "gcd_top_2_arch.h"
#include "gcd_top_2_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::gcd_top_2::GcdContractView;
using cbb_sc::gcd_top_2::GcdRequest;
using cbb_sc::gcd_top_2::GcdResponse;
using cbb_sc::gcd_top_2::GcdTop2Arch;
using cbb_sc::gcd_top_2::GcdTop2Cycle;
using cbb_sc::gcd_top_2::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kGapCycles = 2;
constexpr int kNumCycles = 2000;

struct Stim {
  bool rst = false;
  bool go = false;
  std::uint64_t a = 0;
  std::uint64_t b = 0;
};

struct Operands {
  std::uint64_t a;
  std::uint64_t b;
};

// Contract edges: gcd(0,0), powers of two, coprime, one divides the other,
// full-scale operands, equal operands.
const std::vector<Operands>& vectors() {
  static const std::vector<Operands> v = {
      {0, 0},   {0, 7},   {7, 0},   {12, 18},  {100, 75}, {17, 5},
      {240, 46}, {255, 1}, {255, 255}, {128, 64}, {64, 128}, {1071, 462},
      {3, 7},   {6, 9},   {252, 105}, {1, 255},
  };
  return v;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<bool> go{"go"};
  sc_core::sc_out<std::uint64_t> a{"a"};
  sc_core::sc_out<std::uint64_t> b{"b"};
  sc_core::sc_in<std::uint64_t> out{"out"};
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
  enum Phase { kIdle, kBusy, kGap };

  void record(std::size_t index) {
    outs[index] = out.read();
    dones[index] = done.read();
  }

  // Decides the stimulus for cycle `n` from what was observed at negedge n.
  Stim decide(int n) {
    Stim s;
    if (n < kResetCycles) {
      s.rst = true;
      return s;
    }
    if (phase_ == kIdle && next_vec_ < vectors().size()) {
      s.go = true;
      s.a = vectors()[next_vec_].a;
      s.b = vectors()[next_vec_].b;
      active_vec_ = next_vec_++;
      start_cycle_ = n;
      phase_ = kBusy;
      return s;
    }
    if (phase_ == kGap) {
      if (--gap_ == 0) {
        phase_ = kIdle;
      }
    }
    return s;
  }

  void run() {
    const int n_cycles = kNumCycles;
    outs.assign(static_cast<std::size_t>(n_cycles), 0);
    dones.assign(static_cast<std::size_t>(n_cycles), false);
    stim_.assign(static_cast<std::size_t>(n_cycles), Stim{});
    latencies_.assign(vectors().size(), -1);
    values_.assign(vectors().size(), 0);

    drive(decide(0));
    for (int n = 1; n < n_cycles; ++n) {
      wait(clk.negedge_event());
      record(static_cast<std::size_t>(n - 1));
      on_edge(n - 1);
      drive(decide(n));
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(n_cycles - 1));
    on_edge(n_cycles - 1);

    dump();
    check_contract_view();

    std::cout << "[sc] gcd_top_2 M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  // Called with the outputs recorded for cycle `index`.
  void on_edge(int index) {
    if (!dones[static_cast<std::size_t>(index)]) {
      return;
    }
    if (phase_ != kBusy) {
      expect(false, "spurious done at cycle " + std::to_string(index));
      return;
    }
    latencies_[active_vec_] = index - start_cycle_;
    values_[active_vec_] = outs[static_cast<std::size_t>(index)];
    phase_ = kGap;
    gap_ = kGapCycles;
  }

  void drive(const Stim& s) {
    rst.write(s.rst);
    go.write(s.go);
    a.write(s.a);
    b.write(s.b);
    stim_[static_cast<std::size_t>(cycle_)] = s;
    ++cycle_;
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " width=" << Params::kWidth << "\n";
    for (const Stim& s : stim_) {
      char line[96];
      std::snprintf(line, sizeof(line), "%d %d %02llx %02llx\n", s.rst ? 1 : 0,
                    s.go ? 1 : 0, static_cast<unsigned long long>(s.a),
                    static_cast<unsigned long long>(s.b));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%02llx %d\n",
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]),
                    dones[static_cast<std::size_t>(n)] ? 1 : 0);
      of << line;
    }
  }

  // M_A and M_P must agree on every transaction: result value and latency.
  void check_contract_view() {
    for (std::size_t i = 0; i < vectors().size(); ++i) {
      const Operands& op = vectors()[i];
      GcdRequest request;
      request.a = op.a;
      request.b = op.b;
      const GcdResponse expected = GcdContractView<>::run(request.a, request.b);
      const std::string tag = " vector " + std::to_string(i) + " (a=" +
                              std::to_string(op.a) + ",b=" + std::to_string(op.b) + ")";
      expect(expected.value == GcdContractView<>::gcd(op.a, op.b),
             "M_A self-check" + tag);
      expect(latencies_[i] >= 0, "M_P never asserted done for" + tag);
      if (latencies_[i] < 0) {
        continue;
      }
      expect(values_[i] == expected.value,
             "M_A/M_P value mismatch" + tag + ": m_p=" + std::to_string(values_[i]) +
                 " m_a=" + std::to_string(expected.value));
      expect(latencies_[i] == expected.latency,
             "M_A/M_P latency mismatch" + tag + ": m_p=" +
                 std::to_string(latencies_[i]) + " m_a=" +
                 std::to_string(expected.latency));
    }
    // Reset clears the visible state.
    for (int n = 0; n < kResetCycles; ++n) {
      expect(outs[static_cast<std::size_t>(n)] == 0,
             "M_P out not cleared by reset at cycle " + std::to_string(n));
      expect(!dones[static_cast<std::size_t>(n)],
             "M_P done asserted during reset at cycle " + std::to_string(n));
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  int cycle_ = 0;
  Phase phase_ = kIdle;
  int gap_ = 0;
  std::size_t next_vec_ = 0;
  std::size_t active_vec_ = 0;
  int start_cycle_ = 0;
  std::vector<Stim> stim_;
  std::vector<std::uint64_t> outs;
  std::vector<bool> dones;
  std::vector<int> latencies_;
  std::vector<std::uint64_t> values_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<GcdRequest> req{"req"};
  sc_core::sc_fifo_in<GcdResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (std::size_t i = 0; i < vectors().size(); ++i) {
      GcdRequest request;
      request.a = vectors()[i].a;
      request.b = vectors()[i].b;
      req.write(request);
      const GcdResponse got = rsp.read();
      const GcdResponse expected = GcdContractView<>::run(request.a, request.b);
      if (got.value != expected.value || got.value != GcdContractView<>::gcd(request.a, request.b)) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] gcd_top_2 M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<bool> go{"go"};
  sc_core::sc_signal<std::uint64_t> a{"a"};
  sc_core::sc_signal<std::uint64_t> b{"b"};
  sc_core::sc_signal<std::uint64_t> out{"out"};
  sc_core::sc_signal<bool> done{"done"};

  ScClock clock{"clock"};
  clock.clk(clk);

  GcdTop2Cycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.a(a);
  dut.b(b);
  dut.go(go);
  dut.out(out);
  dut.done(done);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.go(go);
  driver.a(a);
  driver.b(b);
  driver.out(out);
  driver.done(done);

  sc_core::sc_fifo<GcdRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<GcdResponse> arch_rsp{"arch_rsp", 4};
  GcdTop2Arch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] GCD_TOP_2 PAIR PASS\n"
                              : "[sc] GCD_TOP_2 PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
