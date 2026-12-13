// SPDX-License-Identifier: MIT
//
// Testbench for the binary_search_tree_sort companion pair.
//
//   1. sorts eight trees (a full tree, a left chain, a single node, an empty
//      tree, an out-of-range root, a cyclic tree, a tree with a hole, and a
//      subtree root) with the M_P companion, writing build/stim.txt +
//      build/sc_out.txt;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. checks the contract result (in-order traversal) at every result pulse.
//
// Cycle convention (shared with tb_binary_search_tree_sort_cosim.sv): inputs
// are driven at a clk negedge, registers commit at the next posedge, outputs
// are recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "binary_search_tree_sort_arch.h"
#include "binary_search_tree_sort_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::binary_search_tree_sort::BstSortTreeArch;
using cbb_sc::binary_search_tree_sort::BstSortTreeContractView;
using cbb_sc::binary_search_tree_sort::BstSortTreeCycle;
using cbb_sc::binary_search_tree_sort::Params;
using cbb_sc::binary_search_tree_sort::SortRequest;
using cbb_sc::binary_search_tree_sort::SortResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 40;  // > worst-case traversal
constexpr int kGapCycles = 2;
constexpr int kNumVectors = 8;
constexpr int kPerVector = 1 + kHoldCycles + kGapCycles;
constexpr int kNumCycles = kResetCycles + kNumVectors * kPerVector + 2;

const std::uint64_t F = Params::kInvalidPtr;
const std::uint64_t I = Params::kInvalidKey;

struct Tree {
  std::uint64_t keys[Params::kArraySize];
  std::uint64_t left[Params::kArraySize];
  std::uint64_t right[Params::kArraySize];
  std::uint64_t root;
};

// A: full tree {5,3,8,1,4}, root 0.
const Tree kTreeA = {{5, 3, 8, 1, 4}, {1, 3, F, F, F}, {2, 4, F, F, F}, 0};
// B: left chain {5,4,3,2,1} hanging off the root.
const Tree kTreeB = {{5, 4, 3, 2, 1}, {1, 2, 3, 4, F}, {F, F, F, F, F}, 0};
// C: a single node.
const Tree kTreeC = {{42, I, I, I, I}, {F, F, F, F, F}, {F, F, F, F, F}, 0};
// D: empty tree (sentinel root).
const Tree kTreeD = {{I, I, I, I, I}, {F, F, F, F, F}, {F, F, F, F, F}, F};
// E: out-of-range root.
const Tree kTreeE = {{5, 3, 8, 1, 4}, {1, 3, F, F, F}, {2, 4, F, F, F}, 7};
// F: cyclic left chain (0 -> 1 -> 0).
const Tree kTreeF = {{5, 4, I, I, I}, {1, 0, F, F, F}, {F, F, F, F, F}, 0};
// G: tree with a hole (only 0 and 1 occupied).
const Tree kTreeG = {{9, 3, I, I, I}, {1, F, F, F, F}, {F, F, F, F, F}, 0};
// H: tree A but rooted at the interior node 1 (subtree {1,3,4}).
const Tree kTreeH = {{5, 3, 8, 1, 4}, {1, 3, F, F, F}, {2, 4, F, F, F}, 1};

const Tree* const kTrees[kNumVectors] = {&kTreeA, &kTreeB, &kTreeC, &kTreeD,
                                         &kTreeE, &kTreeF, &kTreeG, &kTreeH};

struct Stim {
  bool reset = false;
  bool start = false;
  std::uint64_t root = 0;
  std::uint64_t keys = 0;
  std::uint64_t left = 0;
  std::uint64_t right = 0;
};

std::uint64_t pack_keys(const Tree& t) {
  std::uint64_t d = 0;
  for (int i = 0; i < Params::kArraySize; ++i) d = Params::with_key(d, i, t.keys[i]);
  return d;
}
std::uint64_t pack_left(const Tree& t) {
  std::uint64_t d = 0;
  for (int i = 0; i < Params::kArraySize; ++i) d = Params::with_child(d, i, t.left[i]);
  return d;
}
std::uint64_t pack_right(const Tree& t) {
  std::uint64_t d = 0;
  for (int i = 0; i < Params::kArraySize; ++i) d = Params::with_child(d, i, t.right[i]);
  return d;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].reset = true;
  }
  int cycle = kResetCycles;
  for (int v = 0; v < kNumVectors; ++v) {
    const Tree& t = *kTrees[v];
    for (int h = 0; h <= kHoldCycles + kGapCycles; ++h) {
      Stim s;
      s.start = (h == 0);
      s.root = t.root;
      s.keys = pack_keys(t);
      s.left = pack_left(t);
      s.right = pack_right(t);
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
  sc_core::sc_out<std::uint64_t> root{"root"};
  sc_core::sc_out<std::uint64_t> keys{"keys"};
  sc_core::sc_out<std::uint64_t> left_child{"left_child"};
  sc_core::sc_out<std::uint64_t> right_child{"right_child"};
  sc_core::sc_in<std::uint64_t> sorted_out{"sorted_out"};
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
    check_contract_view();
    check_sorts();
    std::cout << "[sc] binary_search_tree_sort M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    start.write(s.start);
    root.write(s.root);
    keys.write(s.keys);
    left_child.write(s.left);
    right_child.write(s.right);
  }

  void record(std::size_t index) {
    outs_[index].sorted_out = sorted_out.read();
    outs_[index].done = done.read();
    outs_[index].invalid = invalid.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth
       << " array_size=" << Params::kArraySize << "\n";
    for (const Stim& s : stim_) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %d %x %015llx %05llx %05llx\n",
                    s.reset ? 1 : 0, s.start ? 1 : 0,
                    static_cast<unsigned>(s.root),
                    static_cast<unsigned long long>(s.keys),
                    static_cast<unsigned long long>(s.left),
                    static_cast<unsigned long long>(s.right));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%015llx %d %d\n",
                    static_cast<unsigned long long>(
                        outs_[static_cast<std::size_t>(n)].sorted_out),
                    outs_[static_cast<std::size_t>(n)].done ? 1 : 0,
                    outs_[static_cast<std::size_t>(n)].invalid ? 1 : 0);
      of << line;
    }
  }

  // The M_A wrapper steps once per transaction, so the comparison is done on
  // the result cycle of each vector.
  void check_contract_view() {
    for (int v = 0; v < kNumVectors; ++v) {
      const int start_cycle = kResetCycles + v * kPerVector;
      int result_cycle = -1;
      for (int n = start_cycle; n < start_cycle + kPerVector; ++n) {
        if (outs_[static_cast<std::size_t>(n)].done ||
            outs_[static_cast<std::size_t>(n)].invalid) {
          result_cycle = n;
          break;
        }
      }
      const std::string tag = " (vector " + std::to_string(v) + ")";
      expect(result_cycle >= 0, "no result asserted" + tag);
      if (result_cycle < 0) continue;
      const Tree& t = *kTrees[v];
      SortRequest request;
      request.root = t.root;
      request.keys = pack_keys(t);
      request.left = pack_left(t);
      request.right = pack_right(t);
      const SortResponse expected = BstSortTreeContractView<>::apply(request);
      const SortResponse& got = outs_[static_cast<std::size_t>(result_cycle)];
      expect(got.done == expected.done, "M_A/M_P done mismatch" + tag);
      expect(got.invalid == expected.invalid, "M_A/M_P invalid mismatch" + tag);
      expect(got.sorted_out == expected.sorted_out,
             "M_A/M_P sorted_out mismatch" + tag);
    }
  }

  // Contract: the sorted output is the ascending in-order traversal, padded
  // with INVALID_KEY, and it holds after the result pulse.
  void check_sorts() {
    for (int v = 0; v < kNumVectors; ++v) {
      const int start_cycle = kResetCycles + v * kPerVector;
      int result_cycle = -1;
      for (int n = start_cycle; n < start_cycle + kPerVector; ++n) {
        if (outs_[static_cast<std::size_t>(n)].done ||
            outs_[static_cast<std::size_t>(n)].invalid) {
          result_cycle = n;
          break;
        }
      }
      if (result_cycle < 0) continue;
      const std::string tag = " (vector " + std::to_string(v) + ")";
      const Tree& t = *kTrees[v];
      const SortResponse& got = outs_[static_cast<std::size_t>(result_cycle)];
      if (got.invalid) {
        expect(got.sorted_out == Params::all_invalid_keys(),
               "invalid result is not the sentinel pattern" + tag);
        continue;
      }
      std::uint64_t values[Params::kArraySize + 4] = {0};
      const int n = Params::inorder(pack_keys(t), pack_left(t), pack_right(t),
                                    t.root, values);
      expect(n >= 0 && n <= Params::kArraySize, "bad in-order count" + tag);
      std::uint64_t want = Params::all_invalid_keys();
      for (int i = 0; i < n; ++i) want = Params::with_key(want, i, values[i]);
      expect(got.sorted_out == want, "sorted_out mismatch" + tag + ": got=" +
                                         std::to_string(got.sorted_out) +
                                         " want=" + std::to_string(want));
      // sorted_out holds after the pulse (IDLE does not clear it).
      if (result_cycle + 1 < kNumCycles) {
        expect(outs_[static_cast<std::size_t>(result_cycle + 1)].sorted_out ==
                   got.sorted_out,
               "sorted_out not held after the result pulse" + tag);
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
      const Tree& t = *kTrees[v];
      SortRequest request;
      request.root = t.root;
      request.keys = pack_keys(t);
      request.left = pack_left(t);
      request.right = pack_right(t);
      req.write(request);
      const SortResponse got = rsp.read();
      const SortResponse expected = BstSortTreeContractView<>::apply(request);
      if (got.sorted_out != expected.sorted_out || got.done != expected.done ||
          got.invalid != expected.invalid) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << v << "\n";
      }
    }
    std::cout << "[sc] binary_search_tree_sort M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> start{"start"};
  sc_core::sc_signal<std::uint64_t> root{"root"};
  sc_core::sc_signal<std::uint64_t> keys{"keys"};
  sc_core::sc_signal<std::uint64_t> left_child{"left_child"};
  sc_core::sc_signal<std::uint64_t> right_child{"right_child"};
  sc_core::sc_signal<std::uint64_t> sorted_out{"sorted_out"};
  sc_core::sc_signal<bool> done{"done"};
  sc_core::sc_signal<bool> invalid{"invalid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  BstSortTreeCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.start(start);
  dut.root(root);
  dut.keys(keys);
  dut.left_child(left_child);
  dut.right_child(right_child);
  dut.sorted_out(sorted_out);
  dut.done(done);
  dut.invalid(invalid);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.start(start);
  driver.root(root);
  driver.keys(keys);
  driver.left_child(left_child);
  driver.right_child(right_child);
  driver.sorted_out(sorted_out);
  driver.done(done);
  driver.invalid(invalid);

  sc_core::sc_fifo<SortRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SortResponse> arch_rsp{"arch_rsp", 4};
  BstSortTreeArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] BINARY_SEARCH_TREE_SORT PAIR PASS\n"
                              : "[sc] BINARY_SEARCH_TREE_SORT PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
