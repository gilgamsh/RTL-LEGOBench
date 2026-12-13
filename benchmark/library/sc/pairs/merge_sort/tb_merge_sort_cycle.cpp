// SPDX-License-Identifier: MIT
//
// Testbench for the merge_sort companion pair.
//
//   1. sorts eight input vectors (reverse, sorted, duplicates, extremes, all
//      equal) with the M_P companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A architectural schedule cycle by cycle;
//   3. checks the contract result (ascending order) and the fixed latency, and
//      exercises the M_A wrapper.
//
// Cycle convention (shared with tb_merge_sort_cosim.sv): inputs are driven at
// a clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "merge_sort_arch.h"
#include "merge_sort_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::merge_sort::MergeSortArch;
using cbb_sc::merge_sort::MergeSortContractView;
using cbb_sc::merge_sort::MergeSortCycle;
using cbb_sc::merge_sort::Params;
using cbb_sc::merge_sort::SortRequest;
using cbb_sc::merge_sort::SortResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 80;  // > kLatency, so each transaction completes
constexpr int kGapCycles = 2;
constexpr int kNumVectors = 8;
constexpr int kPerVector = 1 + kHoldCycles + kGapCycles;
constexpr int kNumCycles = kResetCycles + kNumVectors * kPerVector + 2;

struct Stim {
  bool rst = false;
  bool start = false;
  std::uint64_t in_data = 0;
};

const int kVectors[kNumVectors][Params::kN] = {
    {7, 6, 5, 4, 3, 2, 1, 0}, {0, 1, 2, 3, 4, 5, 6, 7},
    {3, 1, 4, 1, 5, 9, 2, 6}, {255, 0, 255, 0, 1, 254, 2, 253},
    {5, 5, 5, 5, 5, 5, 5, 5}, {0, 0, 0, 0, 0, 0, 0, 0},
    {128, 64, 32, 16, 8, 4, 2, 1}, {1, 2, 3, 4, 5, 6, 7, 0}};

std::uint64_t pack8(const int* values) {
  std::uint64_t data = 0;
  for (int i = 0; i < Params::kN; ++i) {
    data |= (static_cast<std::uint64_t>(values[i]) & Params::kElemMask)
            << (i * Params::kWidth);
  }
  return data;
}

std::uint64_t vector_input(int v) { return pack8(kVectors[v]); }

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst = true;
  }
  int cycle = kResetCycles;
  for (int v = 0; v < kNumVectors; ++v) {
    // The data bus is held for the whole transaction: the engines that load
    // in a separate LOAD state need it valid after the start edge.
    const std::uint64_t data = vector_input(v);
    for (int h = 0; h <= kHoldCycles + kGapCycles; ++h) {
      Stim s;
      s.start = (h == 0);
      s.in_data = data;
      stim[static_cast<std::size_t>(cycle++)] = s;
    }
  }
  return stim;
}

// Maps a `done` cycle back to the stimulus vector whose start edge it answers.
int vector_for_done_cycle(int n) {
  for (int v = 0; v < kNumVectors; ++v) {
    const int start = kResetCycles + v * kPerVector;
    if (n >= start && n < start + kPerVector) return v;
  }
  return -1;
}

std::uint64_t sorted_of(std::uint64_t in_data) {
  std::uint64_t values[Params::kN];
  for (int i = 0; i < Params::kN; ++i) values[i] = Params::element(in_data, i);
  std::sort(values, values + Params::kN);
  return Params::pack(values);
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<bool> start{"start"};
  sc_core::sc_out<std::uint64_t> in_data{"in_data"};
  sc_core::sc_in<bool> done{"done"};
  sc_core::sc_in<std::uint64_t> out_data{"out_data"};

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
    stim_ = build_stimulus();
    expected_.assign(static_cast<std::size_t>(kNumCycles), SortResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), SortResponse{});

    typename MergeSortContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      expected_[static_cast<std::size_t>(n)] =
          view.step(stim_[static_cast<std::size_t>(n)].rst,
                    stim_[static_cast<std::size_t>(n)].start,
                    stim_[static_cast<std::size_t>(n)].in_data);
    }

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
    check_sorted_results();
    std::cout << "[sc] merge_sort M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    rst.write(s.rst);
    start.write(s.start);
    in_data.write(s.in_data);
  }

  void record(std::size_t index) {
    outs_[index].done = done.read();
    outs_[index].out_data = out_data.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " n=" << Params::kN
       << " width=" << Params::kWidth << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %016llx\n", s.rst ? 1 : 0,
                    s.start ? 1 : 0,
                    static_cast<unsigned long long>(s.in_data));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %016llx\n",
                    outs_[static_cast<std::size_t>(n)].done ? 1 : 0,
                    static_cast<unsigned long long>(
                        outs_[static_cast<std::size_t>(n)].out_data));
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const SortResponse& e = expected_[static_cast<std::size_t>(n)];
      const SortResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.done == e.done, "M_A/M_P done mismatch" + tag);
      expect(g.out_data == e.out_data, "M_A/M_P out_data mismatch" + tag);
    }
  }

  // Contract check: at every done cycle the output is the ascending sort, the
  // done cycle answers the vector whose start edge precedes it, and the latency
  // matches the RTL's schedule.
  void check_sorted_results() {
    int transactions = 0;
    for (int n = 0; n < kNumCycles; ++n) {
      if (!outs_[static_cast<std::size_t>(n)].done) continue;
      ++transactions;
      const std::uint64_t got = outs_[static_cast<std::size_t>(n)].out_data;
      const int v = vector_for_done_cycle(n);
      if (v < 0) {
        expect(false, "done at cycle " + std::to_string(n) +
                          " does not belong to a stimulus vector");
        continue;
      }
      const std::uint64_t in = vector_input(v);
      const std::uint64_t want = sorted_of(in);
      expect(got == want, "sorted result mismatch at cycle " + std::to_string(n) +
                              " (vector " + std::to_string(v) + ")");
      expect(want == MergeSortContractView<>::sort(in),
             "M_A self-check at cycle " + std::to_string(n));
      const int measured = n - (kResetCycles + v * kPerVector);
      expect(measured == Params::kLatency,
             "latency mismatch at cycle " + std::to_string(n) + ": got " +
                 std::to_string(measured) + ", want " +
                 std::to_string(Params::kLatency));
    }
    expect(transactions == kNumVectors,
           "expected " + std::to_string(kNumVectors) + " done pulses, got " +
               std::to_string(transactions));
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<SortResponse> expected_;
  std::vector<SortResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<SortRequest> req{"req"};
  sc_core::sc_fifo_in<SortResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int v = 0; v < kNumVectors; ++v) {
      SortRequest request;
      request.in_data = vector_input(v);
      req.write(request);
      const SortResponse got = rsp.read();
      if (got.out_data != MergeSortContractView<>::sort(request.in_data) ||
          got.out_data != sorted_of(request.in_data)) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << v << "\n";
      }
    }
    std::cout << "[sc] merge_sort M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<bool> start{"start"};
  sc_core::sc_signal<std::uint64_t> in_data{"in_data"};
  sc_core::sc_signal<bool> done{"done"};
  sc_core::sc_signal<std::uint64_t> out_data{"out_data"};

  ScClock clock{"clock"};
  clock.clk(clk);

  MergeSortCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.start(start);
  dut.in_data(in_data);
  dut.done(done);
  dut.out_data(out_data);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.start(start);
  driver.in_data(in_data);
  driver.done(done);
  driver.out_data(out_data);

  sc_core::sc_fifo<SortRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SortResponse> arch_rsp{"arch_rsp", 4};
  MergeSortArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] MERGE_SORT PAIR PASS\n"
                              : "[sc] MERGE_SORT PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
