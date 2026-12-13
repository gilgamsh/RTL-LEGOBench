// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the rptr_empty companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks two properties independently of both models: the Gray address
//      is always the Gray encoding of the binary address, and once empty is
//      asserted with a static synchronized write pointer the read pointer must
//      stop advancing (otherwise the FIFO underflows).
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "rptr_empty_arch.h"
#include "rptr_empty_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rptr_empty::bin_to_gray;
using cbb_sc::rptr_empty::Params;
using cbb_sc::rptr_empty::RptrEmptyArch;
using cbb_sc::rptr_empty::RptrEmptyContractView;
using cbb_sc::rptr_empty::RptrEmptyCycle;
using cbb_sc::rptr_empty::RptrRequest;
using cbb_sc::rptr_empty::RptrResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kSweep = 40;          // walk the full Gray pointer range
constexpr int kHold = 20;           // static write pointer: the read side drains
constexpr int kRandom = 40;
constexpr int kResetPulse = 2;
constexpr int kDrain = 2;
constexpr int kSweepStart = kResetCycles;
constexpr int kHoldStart = kSweepStart + kSweep;
constexpr int kRandomStart = kHoldStart + kHold;
constexpr int kNumCycles = kRandomStart + kRandom + kResetPulse + kDrain;

struct Stim {
  bool rst_n = true;
  bool rd_en = false;
  std::uint64_t wr_ptr = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0xE111u;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }
  // Sweep the synchronized write pointer over every Gray code while reading, so
  // the read pointer chases it and empty toggles repeatedly.
  for (int i = 0; i < kSweep; ++i) {
    Stim s;
    s.rd_en = true;
    s.wr_ptr = bin_to_gray(static_cast<std::uint64_t>(i % (1 << Params::kPtrWidth)));
    stim[static_cast<std::size_t>(kSweepStart + i)] = s;
  }
  // Static write pointer: the read side must drain to empty and then stop.
  const std::uint64_t held = bin_to_gray(static_cast<std::uint64_t>(1 << Params::kAddrWidth));
  for (int i = 0; i < kHold; ++i) {
    Stim s;
    s.rd_en = true;
    s.wr_ptr = held;
    stim[static_cast<std::size_t>(kHoldStart + i)] = s;
  }
  for (int i = 0; i < kRandom; ++i) {
    Stim s;
    s.rd_en = ((lcg(state) >> 5) & 1u) != 0;
    s.wr_ptr = lcg(state) & Params::kPtrMask;
    stim[static_cast<std::size_t>(kRandomStart + i)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kRandomStart + kRandom + i)].rst_n = false;
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.rd_en = true;
    s.wr_ptr = bin_to_gray(static_cast<std::uint64_t>(i + 1));
    stim[static_cast<std::size_t>(kRandomStart + kRandom + kResetPulse + i)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> rd_en{"rd_en"};
  sc_core::sc_out<std::uint64_t> wr_ptr{"wr_ptr"};
  sc_core::sc_in<bool> empty{"empty"};
  sc_core::sc_in<std::uint64_t> bin_addr{"bin_addr"};
  sc_core::sc_in<std::uint64_t> grey_addr{"grey_addr"};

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
    rd_en.write(s.rd_en);
    wr_ptr.write(s.wr_ptr);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    empties.assign(static_cast<std::size_t>(kNumCycles), false);
    bins.assign(static_cast<std::size_t>(kNumCycles), 0);
    greys.assign(static_cast<std::size_t>(kNumCycles), 0);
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
    check_gray_encoding();
    check_empty_stops_pointer(stim);

    std::cout << "[sc] rptr_empty M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    empties[index] = empty.read();
    bins[index] = bin_addr.read();
    greys[index] = grey_addr.read();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " addr_width=" << Params::kAddrWidth
       << " ptr_width=" << Params::kPtrWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %0*llx\n", s.rst_n ? 1 : 0,
                    s.rd_en ? 1 : 0, (Params::kPtrWidth + 3) / 4,
                    static_cast<unsigned long long>(s.wr_ptr));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %0*llx %0*llx\n",
                    empties[static_cast<std::size_t>(n)] ? 1 : 0,
                    (Params::kAddrWidth + 3) / 4,
                    static_cast<unsigned long long>(bins[static_cast<std::size_t>(n)]),
                    (Params::kPtrWidth + 3) / 4,
                    static_cast<unsigned long long>(greys[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    RptrEmptyContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      RptrRequest request;
      request.rd_rst_n = stim[static_cast<std::size_t>(n)].rst_n;
      request.rd_en = stim[static_cast<std::size_t>(n)].rd_en;
      request.wr_ptr_sync = stim[static_cast<std::size_t>(n)].wr_ptr;
      const RptrResponse expected = view.apply(request);
      expect(empties[static_cast<std::size_t>(n)] == expected.fifo_empty,
             "M_A/M_P empty mismatch at cycle " + std::to_string(n));
      expect(bins[static_cast<std::size_t>(n)] == expected.rd_bin_addr,
             "M_A/M_P bin mismatch at cycle " + std::to_string(n));
      expect(greys[static_cast<std::size_t>(n)] == expected.rd_grey_addr,
             "M_A/M_P grey mismatch at cycle " + std::to_string(n));
    }
  }

  // gray[i] = bin[i] ^ bin[i+1] holds for every bit whose neighbour is visible
  // in o_rd_bin_addr, independently of the flag logic.
  void check_gray_encoding() {
    for (int n = 0; n < kNumCycles; ++n) {
      const std::uint64_t bin = bins[static_cast<std::size_t>(n)];
      const std::uint64_t grey = greys[static_cast<std::size_t>(n)];
      for (int i = 0; i + 1 < Params::kAddrWidth; ++i) {
        const std::uint64_t expected = ((bin >> i) ^ (bin >> (i + 1))) & 1u;
        expect(((grey >> i) & 1u) == expected,
               "Gray encoding wrong at bit " + std::to_string(i) + " cycle " +
                   std::to_string(n));
      }
    }
  }

  // The read side must never consume from an empty FIFO. Note the flag is
  // registered and computed from the NEXT Gray pointer, so empty asserts on the
  // very edge the pointer lands on the synchronized write pointer; the gating
  // property is therefore "empty on the PREVIOUS cycle => the pointer holds".
  void check_empty_stops_pointer(const std::vector<Stim>& stim) {
    int held_cycles = 0;
    for (int n = 1; n < kNumCycles; ++n) {
      const Stim& prev = stim[static_cast<std::size_t>(n - 1)];
      const Stim& cur = stim[static_cast<std::size_t>(n)];
      if (!cur.rst_n || !prev.rst_n || !cur.rd_en) {
        continue;
      }
      if (!empties[static_cast<std::size_t>(n - 1)]) {
        continue;
      }
      ++held_cycles;
      expect(bins[static_cast<std::size_t>(n)] == bins[static_cast<std::size_t>(n - 1)],
             "read pointer advanced out of an empty FIFO at cycle " + std::to_string(n));
    }
    expect(held_cycles > 0, "stimulus never presented rd_en while already empty");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<bool> empties;
  std::vector<std::uint64_t> bins;
  std::vector<std::uint64_t> greys;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<RptrRequest> req{"req"};
  sc_core::sc_fifo_in<RptrResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    RptrEmptyContractView<> view;
    for (int i = 0; i < 16; ++i) {
      RptrRequest request;
      request.rd_rst_n = true;
      request.rd_en = true;
      request.wr_ptr_sync = bin_to_gray(static_cast<std::uint64_t>(i % 6));
      req.write(request);
      const RptrResponse got = rsp.read();
      const RptrResponse expected = view.apply(request);
      if (got.fifo_empty != expected.fifo_empty ||
          got.rd_bin_addr != expected.rd_bin_addr ||
          got.rd_grey_addr != expected.rd_grey_addr) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] rptr_empty M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> rd_en{"rd_en"};
  sc_core::sc_signal<std::uint64_t> wr_ptr{"wr_ptr"};
  sc_core::sc_signal<bool> empty{"empty"};
  sc_core::sc_signal<std::uint64_t> bin_addr{"bin_addr"};
  sc_core::sc_signal<std::uint64_t> grey_addr{"grey_addr"};

  ScClock clock{"clock"};
  clock.clk(clk);

  RptrEmptyCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rd_rst_n(rst_n);
  dut.rd_en(rd_en);
  dut.wr_ptr_sync(wr_ptr);
  dut.fifo_empty(empty);
  dut.rd_bin_addr(bin_addr);
  dut.rd_grey_addr(grey_addr);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.rd_en(rd_en);
  driver.wr_ptr(wr_ptr);
  driver.empty(empty);
  driver.bin_addr(bin_addr);
  driver.grey_addr(grey_addr);

  sc_core::sc_fifo<RptrRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<RptrResponse> arch_rsp{"arch_rsp", 4};
  RptrEmptyArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RPTR_EMPTY PAIR PASS\n"
                              : "[sc] RPTR_EMPTY PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
