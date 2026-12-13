// SPDX-License-Identifier: MIT
//
// Testbench for the search_binary_search_tree companion pair.
//
//   1. searches a fixed five-node tree for present and absent keys, plus
//      sentinel and out-of-range roots, driving the M_P companion and writing
//      build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A architectural schedule cycle by cycle;
//   3. checks the contract: a found key reports its zero-based in-order rank,
//      an absent key reports invalid.
//
// Cycle convention (shared with tb_search_binary_search_tree_cosim.sv): inputs
// are driven at a clk negedge, registers commit at the next posedge, outputs
// are recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "search_binary_search_tree_arch.h"
#include "search_binary_search_tree_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::search_binary_search_tree::Params;
using cbb_sc::search_binary_search_tree::SearchBinarySearchTreeArch;
using cbb_sc::search_binary_search_tree::SearchBinarySearchTreeCycle;
using cbb_sc::search_binary_search_tree::SearchContractView;
using cbb_sc::search_binary_search_tree::SearchRequest;
using cbb_sc::search_binary_search_tree::SearchResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 20;  // > worst-case search length
constexpr int kGapCycles = 2;
constexpr int kNumVectors = 10;
constexpr int kPerVector = 1 + kHoldCycles + kGapCycles;
constexpr int kNumCycles = kResetCycles + kNumVectors * kPerVector + 2;

// The tree built by bst_tree_construct for the key set {5, 3, 8, 1, 4}:
//   root 0 (key 5), left_child = {1, 3, F, F, F}, right_child = {2, 4, F, F, F}.
std::uint64_t tree_keys() {
  std::uint64_t keys = 0;
  const std::uint64_t values[Params::kArraySize] = {5, 3, 8, 1, 4};
  for (int i = 0; i < Params::kArraySize; ++i) keys = Params::with_key(keys, i, values[i]);
  return keys;
}
std::uint64_t tree_left() {
  std::uint64_t c = Params::all_invalid_children();
  const std::uint64_t values[Params::kArraySize] = {1, 3, Params::kInvalidPtr,
                                                    Params::kInvalidPtr,
                                                    Params::kInvalidPtr};
  for (int i = 0; i < Params::kArraySize; ++i) c = Params::with_child(c, i, values[i]);
  return c;
}
std::uint64_t tree_right() {
  std::uint64_t c = Params::all_invalid_children();
  const std::uint64_t values[Params::kArraySize] = {2, 4, Params::kInvalidPtr,
                                                    Params::kInvalidPtr,
                                                    Params::kInvalidPtr};
  for (int i = 0; i < Params::kArraySize; ++i) c = Params::with_child(c, i, values[i]);
  return c;
}

struct Stim {
  bool reset = false;
  bool start = false;
  std::uint64_t search_key = 0;
  std::uint64_t root = 0;
  std::uint64_t keys = 0;
  std::uint64_t left = 0;
  std::uint64_t right = 0;
};

struct Vector {
  std::uint64_t search_key;
  std::uint64_t root;
};

const Vector kVectors[kNumVectors] = {
    {5, 0}, {1, 0}, {3, 0}, {4, 0}, {8, 0},
    {7, 0}, {0, 0}, {9, 0}, {5, Params::kInvalidPtr}, {5, 5}};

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
      s.search_key = kVectors[v].search_key;
      s.root = kVectors[v].root;
      s.keys = tree_keys();
      s.left = tree_left();
      s.right = tree_right();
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
  sc_core::sc_out<std::uint64_t> search_key{"search_key"};
  sc_core::sc_out<std::uint64_t> root{"root"};
  sc_core::sc_out<std::uint64_t> keys{"keys"};
  sc_core::sc_out<std::uint64_t> left_child{"left_child"};
  sc_core::sc_out<std::uint64_t> right_child{"right_child"};
  sc_core::sc_in<std::uint64_t> key_position{"key_position"};
  sc_core::sc_in<bool> complete_found{"complete_found"};
  sc_core::sc_in<bool> search_invalid{"search_invalid"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), SearchResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), SearchResponse{});

    typename SearchContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      SearchRequest request;
      request.search_key = s.search_key;
      request.root = s.root;
      request.keys = s.keys;
      request.left = s.left;
      request.right = s.right;
      expected_[static_cast<std::size_t>(n)] = view.step(s.reset, request, s.start);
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
    check_searches();
    std::cout << "[sc] search_binary_search_tree M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    start.write(s.start);
    search_key.write(s.search_key);
    root.write(s.root);
    keys.write(s.keys);
    left_child.write(s.left);
    right_child.write(s.right);
  }

  void record(std::size_t index) {
    SearchResponse& o = outs_[index];
    o.key_position = key_position.read();
    o.complete_found = complete_found.read();
    o.search_invalid = search_invalid.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth
       << " array_size=" << Params::kArraySize << "\n";
    for (const Stim& s : stim_) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %d %03llx %x %015llx %05llx %05llx\n",
                    s.reset ? 1 : 0, s.start ? 1 : 0,
                    static_cast<unsigned long long>(s.search_key),
                    static_cast<unsigned>(s.root),
                    static_cast<unsigned long long>(s.keys),
                    static_cast<unsigned long long>(s.left),
                    static_cast<unsigned long long>(s.right));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const SearchResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%x %d %d\n", static_cast<unsigned>(o.key_position),
                    o.complete_found ? 1 : 0, o.search_invalid ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const SearchResponse& e = expected_[static_cast<std::size_t>(n)];
      const SearchResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.key_position == e.key_position, "M_A/M_P key_position mismatch" + tag);
      expect(g.complete_found == e.complete_found, "M_A/M_P complete_found mismatch" + tag);
      expect(g.search_invalid == e.search_invalid, "M_A/M_P search_invalid mismatch" + tag);
    }
  }

  // Contract: a present key reports its zero-based in-order rank; an absent or
  // unreachable key reports invalid with the sentinel position.
  void check_searches() {
    for (int v = 0; v < kNumVectors; ++v) {
      const int start_cycle = kResetCycles + v * kPerVector;
      int result_cycle = -1;
      for (int n = start_cycle; n < start_cycle + kPerVector; ++n) {
        const SearchResponse& o = outs_[static_cast<std::size_t>(n)];
        if (o.complete_found || o.search_invalid) {
          result_cycle = n;
          break;
        }
      }
      const std::string tag = " (vector " + std::to_string(v) + ")";
      expect(result_cycle >= 0, "no result asserted" + tag);
      if (result_cycle < 0) continue;
      SearchRequest request;
      request.search_key = kVectors[v].search_key;
      request.root = kVectors[v].root;
      request.keys = tree_keys();
      request.left = tree_left();
      request.right = tree_right();
      const SearchResponse expected = SearchContractView<>::search(request);
      const SearchResponse& got = outs_[static_cast<std::size_t>(result_cycle)];
      expect(got.complete_found == expected.complete_found,
             "found flag mismatch" + tag);
      expect(got.search_invalid == expected.search_invalid,
             "invalid flag mismatch" + tag);
      expect(got.key_position == expected.key_position,
             "key_position mismatch" + tag + ": m_p=" +
                 std::to_string(got.key_position) + " expected=" +
                 std::to_string(expected.key_position));
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<SearchResponse> expected_;
  std::vector<SearchResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<SearchRequest> req{"req"};
  sc_core::sc_fifo_in<SearchResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int v = 0; v < kNumVectors; ++v) {
      SearchRequest request;
      request.search_key = kVectors[v].search_key;
      request.root = kVectors[v].root;
      request.keys = tree_keys();
      request.left = tree_left();
      request.right = tree_right();
      req.write(request);
      const SearchResponse got = rsp.read();
      const SearchResponse expected = SearchContractView<>::search(request);
      if (got.complete_found != expected.complete_found ||
          got.search_invalid != expected.search_invalid ||
          got.key_position != expected.key_position) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << v << "\n";
      }
    }
    std::cout << "[sc] search_binary_search_tree M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> start{"start"};
  sc_core::sc_signal<std::uint64_t> search_key{"search_key"};
  sc_core::sc_signal<std::uint64_t> root{"root"};
  sc_core::sc_signal<std::uint64_t> keys{"keys"};
  sc_core::sc_signal<std::uint64_t> left_child{"left_child"};
  sc_core::sc_signal<std::uint64_t> right_child{"right_child"};
  sc_core::sc_signal<std::uint64_t> key_position{"key_position"};
  sc_core::sc_signal<bool> complete_found{"complete_found"};
  sc_core::sc_signal<bool> search_invalid{"search_invalid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  SearchBinarySearchTreeCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.start(start);
  dut.search_key(search_key);
  dut.root(root);
  dut.keys(keys);
  dut.left_child(left_child);
  dut.right_child(right_child);
  dut.key_position(key_position);
  dut.complete_found(complete_found);
  dut.search_invalid(search_invalid);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.start(start);
  driver.search_key(search_key);
  driver.root(root);
  driver.keys(keys);
  driver.left_child(left_child);
  driver.right_child(right_child);
  driver.key_position(key_position);
  driver.complete_found(complete_found);
  driver.search_invalid(search_invalid);

  sc_core::sc_fifo<SearchRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SearchResponse> arch_rsp{"arch_rsp", 4};
  SearchBinarySearchTreeArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] SEARCH_BINARY_SEARCH_TREE PAIR PASS\n"
                              : "[sc] SEARCH_BINARY_SEARCH_TREE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
