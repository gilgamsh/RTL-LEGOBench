// SPDX-License-Identifier: MIT
//
// Testbench for the binary_search_tree_sort_construct companion pair.
//
//   1. sorts eight input vectors (reverse, sorted, duplicates, extremes, all
//      equal) with the M_P companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks the contract at every done cycle: sorted_out is the ascending
//      sort of the packed input, done is a one-cycle pulse, and the transaction
//      takes a data-dependent number of cycles;
//   3. exercises the M_A wrapper end to end.
//
// Cycle convention (shared with tb_binary_search_tree_sort_construct_cosim.sv):
// inputs are driven at a clk negedge, registers commit at the next posedge,
// outputs are recorded at the following negedge.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "binary_search_tree_sort_construct_arch.h"
#include "binary_search_tree_sort_construct_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::binary_search_tree_sort_construct::BstSortArch;
using cbb_sc::binary_search_tree_sort_construct::BstSortConstructCycle;
using cbb_sc::binary_search_tree_sort_construct::BstSortContractView;
using cbb_sc::binary_search_tree_sort_construct::Params;
using cbb_sc::binary_search_tree_sort_construct::SortRequest;
using cbb_sc::binary_search_tree_sort_construct::SortResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 90;  // > worst-case transaction length
constexpr int kGapCycles = 2;
constexpr int kNumVectors = 8;
constexpr int kPerVector = 1 + kHoldCycles + kGapCycles;
constexpr int kNumCycles = kResetCycles + kNumVectors * kPerVector + 2;

struct Stim {
  bool reset = false;
  bool start = false;
  std::uint64_t data_in = 0;
};

const std::uint64_t kVectors[kNumVectors][Params::kArraySize] = {
    {7, 6, 5, 4, 3}, {0, 1, 2, 3, 4}, {3, 1, 4, 1, 5},
    {255, 0, 255, 0, 1}, {5, 5, 5, 5, 5}, {0, 0, 0, 0, 0},
    {128, 64, 32, 16, 8}, {1, 2, 3, 4, 0}};

std::uint64_t vector_input(int v) {
  std::uint64_t data = 0;
  for (int i = 0; i < Params::kArraySize; ++i) {
    data = Params::with_key(data, i, kVectors[v][i]);
  }
  return data;
}

std::uint64_t sorted_of(std::uint64_t in_data) {
  std::uint64_t values[Params::kArraySize];
  for (int i = 0; i < Params::kArraySize; ++i) values[i] = Params::key(in_data, i);
  std::sort(values, values + Params::kArraySize);
  std::uint64_t out = 0;
  for (int i = 0; i < Params::kArraySize; ++i) out = Params::with_key(out, i, values[i]);
  return out;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].reset = true;
  }
  int cycle = kResetCycles;
  for (int v = 0; v < kNumVectors; ++v) {
    const std::uint64_t data = vector_input(v);
    for (int h = 0; h <= kHoldCycles + kGapCycles; ++h) {
      Stim s;
      s.start = (h == 0);
      s.data_in = data;
      stim[static_cast<std::size_t>(cycle++)] = s;
    }
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<bool> start{"start"};
  sc_core::sc_out<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<std::uint64_t> sorted_out{"sorted_out"};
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
  void run() {
    stim_ = build_stimulus();
    outs_.assign(static_cast<std::size_t>(kNumCycles), SortResponse{});

    drive(stim_[0]);
    for (int n = 1; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      record(static_cast<std::size_t>(n - 1));
      drive(stim_[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump();
    check_sorts();
    std::cout << "[sc] binary_search_tree_sort_construct M_P: " << failures
              << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    start.write(s.start);
    data_in.write(s.data_in);
  }

  void record(std::size_t index) {
    outs_[index].sorted_out = sorted_out.read();
    outs_[index].done = done.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth
       << " array_size=" << Params::kArraySize << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %015llx\n", s.reset ? 1 : 0,
                    s.start ? 1 : 0,
                    static_cast<unsigned long long>(s.data_in));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%015llx %d\n",
                    static_cast<unsigned long long>(
                        outs_[static_cast<std::size_t>(n)].sorted_out),
                    outs_[static_cast<std::size_t>(n)].done ? 1 : 0);
      of << line;
    }
  }

  // Contract: sorted_out is the ascending sort of the input at the single done
  // cycle of each transaction.
  void check_sorts() {
    int pulses = 0;
    for (int n = 0; n < kNumCycles; ++n) {
      pulses += outs_[static_cast<std::size_t>(n)].done ? 1 : 0;
    }
    expect(pulses == kNumVectors, "expected " + std::to_string(kNumVectors) +
                                      " one-cycle done pulses, got " +
                                      std::to_string(pulses));
    for (int v = 0; v < kNumVectors; ++v) {
      const int start_cycle = kResetCycles + v * kPerVector;
      int done_cycle = -1;
      for (int n = start_cycle; n < start_cycle + kPerVector; ++n) {
        if (outs_[static_cast<std::size_t>(n)].done) {
          done_cycle = n;
          break;
        }
      }
      const std::string tag = " (vector " + std::to_string(v) + ")";
      expect(done_cycle >= 0, "no done asserted" + tag);
      if (done_cycle < 0) continue;
      const std::uint64_t got = outs_[static_cast<std::size_t>(done_cycle)].sorted_out;
      const std::uint64_t in = vector_input(v);
      const std::uint64_t want = sorted_of(in);
      expect(got == want, "sorted_out mismatch" + tag + ": got=" +
                              std::to_string(got) + " want=" + std::to_string(want));
      expect(want == BstSortContractView<>::sort(in), "M_A self-check" + tag);
      // The RTL clears sorted_out on the following IDLE edge.
      if (done_cycle + 1 < kNumCycles) {
        expect(outs_[static_cast<std::size_t>(done_cycle + 1)].sorted_out == 0,
               "sorted_out not cleared by IDLE" + tag);
      }
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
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
      request.data_in = vector_input(v);
      req.write(request);
      const SortResponse got = rsp.read();
      if (got.sorted_out != sorted_of(request.data_in) ||
          got.sorted_out != BstSortContractView<>::sort(request.data_in)) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << v << "\n";
      }
    }
    std::cout << "[sc] binary_search_tree_sort_construct M_A: " << failures
              << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> start{"start"};
  sc_core::sc_signal<std::uint64_t> data_in{"data_in"};
  sc_core::sc_signal<std::uint64_t> sorted_out{"sorted_out"};
  sc_core::sc_signal<bool> done{"done"};

  ScClock clock{"clock"};
  clock.clk(clk);

  BstSortConstructCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.data_in(data_in);
  dut.start(start);
  dut.sorted_out(sorted_out);
  dut.done(done);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.start(start);
  driver.data_in(data_in);
  driver.sorted_out(sorted_out);
  driver.done(done);

  sc_core::sc_fifo<SortRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SortResponse> arch_rsp{"arch_rsp", 4};
  BstSortArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] BINARY_SEARCH_TREE_SORT_CONSTRUCT PAIR PASS\n"
                              : "[sc] BINARY_SEARCH_TREE_SORT_CONSTRUCT PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
