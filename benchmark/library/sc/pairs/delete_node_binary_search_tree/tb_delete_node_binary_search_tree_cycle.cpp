// SPDX-License-Identifier: MIT
//
// Testbench for the delete_node_binary_search_tree companion pair.
//
//   1. deletes leaves, one-child nodes, two-child nodes (including a successor
//      that itself has a left child), an absent key and a sentinel root, driving
//      the M_P companion and writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract relation cycle by cycle;
//   3. checks the contract: the in-order traversal of the modified tree is the
//      original traversal minus the deleted key, and an absent key leaves the
//      tree untouched with delete_invalid set.
//
// Cycle convention (shared with tb_delete_node_binary_search_tree_cosim.sv):
// inputs are driven at a clk negedge, registers commit at the next posedge,
// outputs are recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "delete_node_binary_search_tree_arch.h"
#include "delete_node_binary_search_tree_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::delete_node_binary_search_tree::DeleteContractView;
using cbb_sc::delete_node_binary_search_tree::DeleteNodeBstArch;
using cbb_sc::delete_node_binary_search_tree::DeleteNodeBstCycle;
using cbb_sc::delete_node_binary_search_tree::DeleteRequest;
using cbb_sc::delete_node_binary_search_tree::DeleteResponse;
using cbb_sc::delete_node_binary_search_tree::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 6;
constexpr int kGapCycles = 2;
constexpr int kNumVectors = 12;
constexpr int kPerVector = 1 + kHoldCycles + kGapCycles;
constexpr int kNumCycles = kResetCycles + kNumVectors * kPerVector + 2;

struct Tree {
  const std::uint64_t* keys;
  const std::uint64_t* left;
  const std::uint64_t* right;
  std::uint64_t root;
};

// Tree A: root 0 (5), left 1 (3), right 2 (8); 3 has children 3 (1) and 4 (4).
const std::uint64_t kKeysA[Params::kArraySize] = {5, 3, 8, 1, 4};
const std::uint64_t kLeftA[Params::kArraySize] = {1, 3, Params::kInvalidPtr,
                                                  Params::kInvalidPtr,
                                                  Params::kInvalidPtr};
const std::uint64_t kRightA[Params::kArraySize] = {2, 4, Params::kInvalidPtr,
                                                   Params::kInvalidPtr,
                                                   Params::kInvalidPtr};
// Tree B: root 0 (5), left 1 (3), right 2 (8); 8 has a left child 3 (7), 3 has a
// left child 4 (1). Deleting 5 makes the successor (7) itself have a parent.
const std::uint64_t kKeysB[Params::kArraySize] = {5, 3, 8, 7, 1};
const std::uint64_t kLeftB[Params::kArraySize] = {1, 4, 3, Params::kInvalidPtr,
                                                  Params::kInvalidPtr};
const std::uint64_t kRightB[Params::kArraySize] = {2, Params::kInvalidPtr,
                                                   Params::kInvalidPtr,
                                                   Params::kInvalidPtr,
                                                   Params::kInvalidPtr};

std::uint64_t pack(const std::uint64_t* values, bool children) {
  std::uint64_t data = 0;
  for (int i = 0; i < Params::kArraySize; ++i) {
    data = children ? Params::with_child(data, i, values[i])
                    : Params::with_key(data, i, values[i]);
  }
  return data;
}

struct Vector {
  Tree tree;
  std::uint64_t delete_key;
};

const Tree kTreeA = {kKeysA, kLeftA, kRightA, 0};
const Tree kTreeB = {kKeysB, kLeftB, kRightB, 0};

const Vector kVectors[kNumVectors] = {
    {kTreeA, 1}, {kTreeA, 4}, {kTreeA, 3}, {kTreeA, 8},
    {kTreeA, 5}, {kTreeA, 7}, {kTreeB, 5}, {kTreeB, 8},
    {kTreeB, 1}, {kTreeB, 3}, {kTreeA, 0}, {kTreeA, Params::kInvalidKey}};

struct Stim {
  bool reset = false;
  bool start = false;
  std::uint64_t delete_key = 0;
  std::uint64_t root = 0;
  std::uint64_t keys = 0;
  std::uint64_t left = 0;
  std::uint64_t right = 0;
};

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].reset = true;
  }
  int cycle = kResetCycles;
  for (int v = 0; v < kNumVectors; ++v) {
    for (int h = 0; h <= kHoldCycles + kGapCycles; ++h) {
      Stim s;
      s.start = (h == 0);
      s.delete_key = kVectors[v].delete_key;
      s.root = kVectors[v].tree.root;
      s.keys = pack(kVectors[v].tree.keys, false);
      s.left = pack(kVectors[v].tree.left, true);
      s.right = pack(kVectors[v].tree.right, true);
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
  sc_core::sc_out<std::uint64_t> delete_key{"delete_key"};
  sc_core::sc_out<std::uint64_t> root{"root"};
  sc_core::sc_out<std::uint64_t> keys{"keys"};
  sc_core::sc_out<std::uint64_t> left_child{"left_child"};
  sc_core::sc_out<std::uint64_t> right_child{"right_child"};
  sc_core::sc_in<std::uint64_t> modified_keys{"modified_keys"};
  sc_core::sc_in<std::uint64_t> modified_left{"modified_left"};
  sc_core::sc_in<std::uint64_t> modified_right{"modified_right"};
  sc_core::sc_in<bool> complete_deletion{"complete_deletion"};
  sc_core::sc_in<bool> delete_invalid{"delete_invalid"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), DeleteResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), DeleteResponse{});

    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      DeleteRequest request;
      request.delete_key = s.delete_key;
      request.root = s.root;
      request.keys = s.keys;
      request.left = s.left;
      request.right = s.right;
      if (s.reset) {
        DeleteResponse rsp;
        rsp.modified_keys = Params::all_invalid_keys();
        rsp.modified_left = Params::all_invalid_children();
        rsp.modified_right = Params::all_invalid_children();
        expected_[static_cast<std::size_t>(n)] = rsp;
      } else if (s.start) {
        expected_[static_cast<std::size_t>(n)] = DeleteContractView<>::apply(request);
      } else {
        // complete_deletion/delete_invalid clear every cycle; the modified tree
        // holds.
        DeleteResponse rsp;
        rsp.modified_keys = expected_[static_cast<std::size_t>(n - 1)].modified_keys;
        rsp.modified_left = expected_[static_cast<std::size_t>(n - 1)].modified_left;
        rsp.modified_right = expected_[static_cast<std::size_t>(n - 1)].modified_right;
        expected_[static_cast<std::size_t>(n)] = rsp;
      }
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
    check_deletions();
    std::cout << "[sc] delete_node_binary_search_tree M_P: " << failures
              << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    start.write(s.start);
    delete_key.write(s.delete_key);
    root.write(s.root);
    keys.write(s.keys);
    left_child.write(s.left);
    right_child.write(s.right);
  }

  void record(std::size_t index) {
    DeleteResponse& o = outs_[index];
    o.modified_keys = modified_keys.read();
    o.modified_left = modified_left.read();
    o.modified_right = modified_right.read();
    o.complete_deletion = complete_deletion.read();
    o.delete_invalid = delete_invalid.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth
       << " array_size=" << Params::kArraySize << "\n";
    for (const Stim& s : stim_) {
      char line[160];
      std::snprintf(line, sizeof(line), "%d %d %03llx %x %015llx %05llx %05llx\n",
                    s.reset ? 1 : 0, s.start ? 1 : 0,
                    static_cast<unsigned long long>(s.delete_key),
                    static_cast<unsigned>(s.root),
                    static_cast<unsigned long long>(s.keys),
                    static_cast<unsigned long long>(s.left),
                    static_cast<unsigned long long>(s.right));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const DeleteResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[128];
      std::snprintf(line, sizeof(line), "%015llx %05llx %05llx %d %d\n",
                    static_cast<unsigned long long>(o.modified_keys),
                    static_cast<unsigned long long>(o.modified_left),
                    static_cast<unsigned long long>(o.modified_right),
                    o.complete_deletion ? 1 : 0, o.delete_invalid ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const DeleteResponse& e = expected_[static_cast<std::size_t>(n)];
      const DeleteResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.modified_keys == e.modified_keys, "M_A/M_P modified_keys mismatch" + tag);
      expect(g.modified_left == e.modified_left, "M_A/M_P modified_left mismatch" + tag);
      expect(g.modified_right == e.modified_right, "M_A/M_P modified_right mismatch" + tag);
      expect(g.complete_deletion == e.complete_deletion,
             "M_A/M_P complete_deletion mismatch" + tag);
      expect(g.delete_invalid == e.delete_invalid, "M_A/M_P delete_invalid mismatch" + tag);
    }
  }

  // Contract: a present key is removed (in-order traversal minus that key) and
  // complete_deletion is a one-cycle pulse; an absent key leaves the tree
  // untouched and pulses delete_invalid.
  void check_deletions() {
    for (int v = 0; v < kNumVectors; ++v) {
      const int start_cycle = kResetCycles + v * kPerVector;
      // record(k) holds the outputs produced from the inputs driven at cycle k,
      // so the `start` cycle itself carries the deletion result.
      const DeleteResponse& o = outs_[static_cast<std::size_t>(start_cycle)];
      const std::string tag = " (vector " + std::to_string(v) + ", key " +
                              std::to_string(kVectors[v].delete_key) + ")";
      const std::uint64_t in_keys = pack(kVectors[v].tree.keys, false);
      const std::uint64_t in_left = pack(kVectors[v].tree.left, true);
      const std::uint64_t in_right = pack(kVectors[v].tree.right, true);
      const bool expect_valid = Params::delete_key(
          in_keys, in_left, in_right, kVectors[v].tree.root,
          kVectors[v].delete_key).valid;
      expect(o.complete_deletion == expect_valid,
             "complete_deletion mismatch" + tag);
      expect(o.delete_invalid == !expect_valid, "delete_invalid mismatch" + tag);
      if (!expect_valid) {
        expect(o.modified_keys == in_keys, "invalid delete modified keys" + tag);
        expect(o.modified_left == in_left, "invalid delete modified left" + tag);
        expect(o.modified_right == in_right, "invalid delete modified right" + tag);
        continue;
      }
      std::uint64_t before[8] = {0};
      std::uint64_t after[8] = {0};
      const int n_before = Params::inorder(in_keys, in_left, in_right,
                                           kVectors[v].tree.root, before);
      const int n_after = Params::inorder(o.modified_keys, o.modified_left,
                                          o.modified_right, kVectors[v].tree.root,
                                          after);
      expect(n_after == n_before - 1,
             "in-order node count " + std::to_string(n_after) + " != " +
                 std::to_string(n_before - 1) + tag);
      // The traversal must be the original one with one occurrence removed.
      bool removed_once = false;
      bool matched = (n_after == n_before - 1);
      int b = 0;
      for (int a = 0; matched && a < n_after; ++a) {
        if (!removed_once && before[b] == kVectors[v].delete_key) {
          removed_once = true;
          ++b;
        }
        if (before[b] != after[a]) matched = false;
        ++b;
      }
      if (matched && !removed_once && b < n_before && before[b] == kVectors[v].delete_key) {
        removed_once = true;
      }
      expect(matched && removed_once, "in-order traversal not the original minus the key" + tag);
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<DeleteResponse> expected_;
  std::vector<DeleteResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<DeleteRequest> req{"req"};
  sc_core::sc_fifo_in<DeleteResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int v = 0; v < kNumVectors; ++v) {
      DeleteRequest request;
      request.delete_key = kVectors[v].delete_key;
      request.root = kVectors[v].tree.root;
      request.keys = pack(kVectors[v].tree.keys, false);
      request.left = pack(kVectors[v].tree.left, true);
      request.right = pack(kVectors[v].tree.right, true);
      req.write(request);
      const DeleteResponse got = rsp.read();
      const DeleteResponse expected = DeleteContractView<>::apply(request);
      if (got.modified_keys != expected.modified_keys ||
          got.modified_left != expected.modified_left ||
          got.modified_right != expected.modified_right ||
          got.complete_deletion != expected.complete_deletion ||
          got.delete_invalid != expected.delete_invalid) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << v << "\n";
      }
    }
    std::cout << "[sc] delete_node_binary_search_tree M_A: " << failures
              << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> start{"start"};
  sc_core::sc_signal<std::uint64_t> delete_key{"delete_key"};
  sc_core::sc_signal<std::uint64_t> root{"root"};
  sc_core::sc_signal<std::uint64_t> keys{"keys"};
  sc_core::sc_signal<std::uint64_t> left_child{"left_child"};
  sc_core::sc_signal<std::uint64_t> right_child{"right_child"};
  sc_core::sc_signal<std::uint64_t> modified_keys{"modified_keys"};
  sc_core::sc_signal<std::uint64_t> modified_left{"modified_left"};
  sc_core::sc_signal<std::uint64_t> modified_right{"modified_right"};
  sc_core::sc_signal<bool> complete_deletion{"complete_deletion"};
  sc_core::sc_signal<bool> delete_invalid{"delete_invalid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  DeleteNodeBstCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.start(start);
  dut.delete_key(delete_key);
  dut.root(root);
  dut.keys(keys);
  dut.left_child(left_child);
  dut.right_child(right_child);
  dut.modified_keys(modified_keys);
  dut.modified_left_child(modified_left);
  dut.modified_right_child(modified_right);
  dut.complete_deletion(complete_deletion);
  dut.delete_invalid(delete_invalid);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.start(start);
  driver.delete_key(delete_key);
  driver.root(root);
  driver.keys(keys);
  driver.left_child(left_child);
  driver.right_child(right_child);
  driver.modified_keys(modified_keys);
  driver.modified_left(modified_left);
  driver.modified_right(modified_right);
  driver.complete_deletion(complete_deletion);
  driver.delete_invalid(delete_invalid);

  sc_core::sc_fifo<DeleteRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<DeleteResponse> arch_rsp{"arch_rsp", 4};
  DeleteNodeBstArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] DELETE_NODE_BST PAIR PASS\n"
                              : "[sc] DELETE_NODE_BST PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
