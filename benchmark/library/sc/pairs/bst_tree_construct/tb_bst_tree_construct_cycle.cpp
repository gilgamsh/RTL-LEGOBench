// SPDX-License-Identifier: MIT
//
// Testbench for the bst_tree_construct companion pair.
//
//   1. builds trees from eight key sets (increasing, decreasing, mixed,
//      duplicates, an all-ones sentinel key) with the M_P companion, writing
//      build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A architectural schedule cycle by cycle;
//   3. checks the contract: the in-order traversal of a valid tree is the
//      sorted key set, and an invalid input reports invalid with sentinels.
//
// Cycle convention (shared with tb_bst_tree_construct_cosim.sv): inputs are
// driven at a clk negedge, registers commit at the next posedge, outputs are
// recorded at the following negedge.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "bst_tree_construct_arch.h"
#include "bst_tree_construct_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::bst_tree_construct::BstContractView;
using cbb_sc::bst_tree_construct::BstRequest;
using cbb_sc::bst_tree_construct::BstResponse;
using cbb_sc::bst_tree_construct::BstTreeConstructArch;
using cbb_sc::bst_tree_construct::BstTreeConstructCycle;
using cbb_sc::bst_tree_construct::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 60;  // > worst-case transaction length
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
    {5, 3, 8, 1, 4}, {1, 2, 3, 4, 5}, {5, 4, 3, 2, 1},
    {10, 10, 3, 4, 5}, {Params::kInvalidKey, 1, 2, 3, 4},
    {7, 7, 7, 7, 7}, {0, 0, 0, 0, 0}, {100, 50, 150, 25, 75}};

std::uint64_t pack_keys(const std::uint64_t* keys) {
  std::uint64_t data = 0;
  for (int i = 0; i < Params::kArraySize; ++i) {
    data = Params::with_key(data, i, keys[i]);
  }
  return data;
}

std::uint64_t vector_input(int v) { return pack_keys(kVectors[v]); }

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
  sc_core::sc_in<std::uint64_t> keys{"keys"};
  sc_core::sc_in<std::uint64_t> left_child{"left_child"};
  sc_core::sc_in<std::uint64_t> right_child{"right_child"};
  sc_core::sc_in<std::uint64_t> root{"root"};
  sc_core::sc_in<bool> done{"done"};
  sc_core::sc_in<bool> invalid{"invalid"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), BstResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), BstResponse{});

    typename BstContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      expected_[static_cast<std::size_t>(n)] =
          view.step(stim_[static_cast<std::size_t>(n)].reset,
                    stim_[static_cast<std::size_t>(n)].start,
                    stim_[static_cast<std::size_t>(n)].data_in);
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
    check_trees();
    std::cout << "[sc] bst_tree_construct M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    start.write(s.start);
    data_in.write(s.data_in);
  }

  void record(std::size_t index) {
    BstResponse& o = outs_[index];
    o.keys = keys.read();
    o.left_child = left_child.read();
    o.right_child = right_child.read();
    o.root = root.read();
    o.done = done.read();
    o.invalid = invalid.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth
       << " array_size=" << Params::kArraySize << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %020llx\n", s.reset ? 1 : 0,
                    s.start ? 1 : 0,
                    static_cast<unsigned long long>(s.data_in));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const BstResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[128];
      std::snprintf(line, sizeof(line), "%020llx %05llx %05llx %x %d %d\n",
                    static_cast<unsigned long long>(o.keys),
                    static_cast<unsigned long long>(o.left_child),
                    static_cast<unsigned long long>(o.right_child),
                    static_cast<unsigned>(o.root), o.done ? 1 : 0,
                    o.invalid ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const BstResponse& e = expected_[static_cast<std::size_t>(n)];
      const BstResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.keys == e.keys, "M_A/M_P keys mismatch" + tag);
      expect(g.left_child == e.left_child, "M_A/M_P left_child mismatch" + tag);
      expect(g.right_child == e.right_child, "M_A/M_P right_child mismatch" + tag);
      expect(g.root == e.root, "M_A/M_P root mismatch" + tag);
      expect(g.done == e.done, "M_A/M_P done mismatch" + tag);
      expect(g.invalid == e.invalid, "M_A/M_P invalid mismatch" + tag);
    }
  }

  // Contract: the in-order traversal of a valid tree is the sorted key set;
  // an invalid input reports invalid with the sentinel encoding.
  void check_trees() {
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
      const BstResponse& o = outs_[static_cast<std::size_t>(done_cycle)];
      const std::uint64_t in = vector_input(v);
      const bool expect_invalid = Params::invalid_input(in);
      expect(o.invalid == expect_invalid,
             "invalid flag mismatch" + tag + ": m_p=" +
                 std::to_string(o.invalid) + " expected=" +
                 std::to_string(expect_invalid));
      if (expect_invalid) {
        expect(o.keys == Params::all_invalid_keys(), "keys not sentinels" + tag);
        expect(o.root == Params::kInvalidPtr, "root not sentinel" + tag);
        continue;
      }
      std::uint64_t traversal[8] = {0};
      const int count = BstContractView<>::sorted_keys(
          o.keys, o.left_child, o.right_child, o.root, traversal);
      expect(count == Params::kArraySize,
             "in-order traversal visited " + std::to_string(count) +
                 " nodes, expected " + std::to_string(Params::kArraySize) + tag);
      std::uint64_t sorted[Params::kArraySize];
      for (int i = 0; i < Params::kArraySize; ++i) {
        sorted[i] = Params::key(in, i);
      }
      std::sort(sorted, sorted + Params::kArraySize);
      bool ordered = count == Params::kArraySize;
      for (int i = 0; ordered && i < Params::kArraySize; ++i) {
        ordered = traversal[i] == sorted[i];
      }
      expect(ordered, "in-order traversal is not the sorted key set" + tag);
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<BstResponse> expected_;
  std::vector<BstResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<BstRequest> req{"req"};
  sc_core::sc_fifo_in<BstResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int v = 0; v < kNumVectors; ++v) {
      BstRequest request;
      request.data_in = vector_input(v);
      req.write(request);
      const BstResponse got = rsp.read();
      const bool expect_invalid = Params::invalid_input(request.data_in);
      if (got.invalid != expect_invalid || !got.done) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << v << "\n";
        continue;
      }
      if (expect_invalid) continue;
      std::uint64_t traversal[8] = {0};
      const int count = BstContractView<>::sorted_keys(
          got.keys, got.left_child, got.right_child, got.root, traversal);
      if (count != Params::kArraySize) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper traversal " << v << "\n";
      }
    }
    std::cout << "[sc] bst_tree_construct M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> start{"start"};
  sc_core::sc_signal<std::uint64_t> data_in{"data_in"};
  sc_core::sc_signal<std::uint64_t> keys{"keys"};
  sc_core::sc_signal<std::uint64_t> left_child{"left_child"};
  sc_core::sc_signal<std::uint64_t> right_child{"right_child"};
  sc_core::sc_signal<std::uint64_t> root{"root"};
  sc_core::sc_signal<bool> done{"done"};
  sc_core::sc_signal<bool> invalid{"invalid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  BstTreeConstructCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.start(start);
  dut.data_in(data_in);
  dut.keys(keys);
  dut.left_child(left_child);
  dut.right_child(right_child);
  dut.root(root);
  dut.done(done);
  dut.invalid(invalid);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.start(start);
  driver.data_in(data_in);
  driver.keys(keys);
  driver.left_child(left_child);
  driver.right_child(right_child);
  driver.root(root);
  driver.done(done);
  driver.invalid(invalid);

  sc_core::sc_fifo<BstRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<BstResponse> arch_rsp{"arch_rsp", 4};
  BstTreeConstructArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] BST_TREE_CONSTRUCT PAIR PASS\n"
                              : "[sc] BST_TREE_CONSTRUCT PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
