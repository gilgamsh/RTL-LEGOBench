// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the wptr_full companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks two properties independently of both models: the Gray address
//      is always the Gray encoding of the binary address, and the write pointer
//      must never advance out of a full FIFO.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "wptr_full_arch.h"
#include "wptr_full_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::wptr_full::bin_to_gray;
using cbb_sc::wptr_full::Params;
using cbb_sc::wptr_full::WptrFullArch;
using cbb_sc::wptr_full::WptrFullContractView;
using cbb_sc::wptr_full::WptrFullCycle;
using cbb_sc::wptr_full::WptrRequest;
using cbb_sc::wptr_full::WptrResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kSweep = 40;
constexpr int kHold = 48;  // long enough for the pointer to wrap into full
constexpr int kRandom = 40;
constexpr int kResetPulse = 2;
constexpr int kDrain = 2;
constexpr int kSweepStart = kResetCycles;
constexpr int kHoldStart = kSweepStart + kSweep;
constexpr int kRandomStart = kHoldStart + kHold;
constexpr int kNumCycles = kRandomStart + kRandom + kResetPulse + kDrain;

struct Stim {
  bool rst_n = true;
  bool wr_en = false;
  std::uint64_t rd_ptr = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0xF011u;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }
  // Chase every Gray code of the synchronized read pointer while writing, so
  // the full flag toggles across the whole pointer range.
  for (int i = 0; i < kSweep; ++i) {
    Stim s;
    s.wr_en = true;
    s.rd_ptr = bin_to_gray(static_cast<std::uint64_t>(i % (1 << Params::kPtrWidth)));
    stim[static_cast<std::size_t>(kSweepStart + i)] = s;
  }
  // Static read pointer: the write side must fill up and then stop.
  const std::uint64_t held = bin_to_gray(static_cast<std::uint64_t>(1 << Params::kAddrWidth));
  for (int i = 0; i < kHold; ++i) {
    Stim s;
    s.wr_en = true;
    s.rd_ptr = held;
    stim[static_cast<std::size_t>(kHoldStart + i)] = s;
  }
  for (int i = 0; i < kRandom; ++i) {
    Stim s;
    s.wr_en = ((lcg(state) >> 5) & 1u) != 0;
    s.rd_ptr = lcg(state) & Params::kPtrMask;
    stim[static_cast<std::size_t>(kRandomStart + i)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kRandomStart + kRandom + i)].rst_n = false;
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.wr_en = true;
    s.rd_ptr = bin_to_gray(static_cast<std::uint64_t>(i + 1));
    stim[static_cast<std::size_t>(kRandomStart + kRandom + kResetPulse + i)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> wr_en{"wr_en"};
  sc_core::sc_out<std::uint64_t> rd_ptr{"rd_ptr"};
  sc_core::sc_in<bool> full{"full"};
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
    wr_en.write(s.wr_en);
    rd_ptr.write(s.rd_ptr);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    fulls.assign(static_cast<std::size_t>(kNumCycles), false);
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
    check_full_stops_pointer(stim);

    std::cout << "[sc] wptr_full M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    fulls[index] = full.read();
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
                    s.wr_en ? 1 : 0, (Params::kPtrWidth + 3) / 4,
                    static_cast<unsigned long long>(s.rd_ptr));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %0*llx %0*llx\n",
                    fulls[static_cast<std::size_t>(n)] ? 1 : 0,
                    (Params::kAddrWidth + 3) / 4,
                    static_cast<unsigned long long>(bins[static_cast<std::size_t>(n)]),
                    (Params::kPtrWidth + 3) / 4,
                    static_cast<unsigned long long>(greys[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    WptrFullContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      WptrRequest request;
      request.wr_rst_n = stim[static_cast<std::size_t>(n)].rst_n;
      request.wr_en = stim[static_cast<std::size_t>(n)].wr_en;
      request.rd_ptr_sync = stim[static_cast<std::size_t>(n)].rd_ptr;
      const WptrResponse expected = view.apply(request);
      expect(fulls[static_cast<std::size_t>(n)] == expected.fifo_full,
             "M_A/M_P full mismatch at cycle " + std::to_string(n));
      expect(bins[static_cast<std::size_t>(n)] == expected.wr_bin_addr,
             "M_A/M_P bin mismatch at cycle " + std::to_string(n));
      expect(greys[static_cast<std::size_t>(n)] == expected.wr_grey_addr,
             "M_A/M_P grey mismatch at cycle " + std::to_string(n));
    }
  }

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

  // The write side must never push into a full FIFO. full is registered and
  // computed from the NEXT Gray pointer, so it asserts on the edge the pointer
  // reaches the full condition; the gating property is "full on the PREVIOUS
  // cycle => the pointer holds".
  void check_full_stops_pointer(const std::vector<Stim>& stim) {
    int held_cycles = 0;
    for (int n = 1; n < kNumCycles; ++n) {
      const Stim& prev = stim[static_cast<std::size_t>(n - 1)];
      const Stim& cur = stim[static_cast<std::size_t>(n)];
      if (!cur.rst_n || !prev.rst_n || !cur.wr_en) {
        continue;
      }
      if (!fulls[static_cast<std::size_t>(n - 1)]) {
        continue;
      }
      ++held_cycles;
      expect(bins[static_cast<std::size_t>(n)] == bins[static_cast<std::size_t>(n - 1)],
             "write pointer advanced into a full FIFO at cycle " + std::to_string(n));
    }
    expect(held_cycles > 0, "stimulus never presented wr_en while already full");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<bool> fulls;
  std::vector<std::uint64_t> bins;
  std::vector<std::uint64_t> greys;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<WptrRequest> req{"req"};
  sc_core::sc_fifo_in<WptrResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    WptrFullContractView<> view;
    for (int i = 0; i < 16; ++i) {
      WptrRequest request;
      request.wr_rst_n = true;
      request.wr_en = true;
      request.rd_ptr_sync = bin_to_gray(static_cast<std::uint64_t>(i % 6));
      req.write(request);
      const WptrResponse got = rsp.read();
      const WptrResponse expected = view.apply(request);
      if (got.fifo_full != expected.fifo_full ||
          got.wr_bin_addr != expected.wr_bin_addr ||
          got.wr_grey_addr != expected.wr_grey_addr) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] wptr_full M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> wr_en{"wr_en"};
  sc_core::sc_signal<std::uint64_t> rd_ptr{"rd_ptr"};
  sc_core::sc_signal<bool> full{"full"};
  sc_core::sc_signal<std::uint64_t> bin_addr{"bin_addr"};
  sc_core::sc_signal<std::uint64_t> grey_addr{"grey_addr"};

  ScClock clock{"clock"};
  clock.clk(clk);

  WptrFullCycle<> dut{"dut"};
  dut.clk(clk);
  dut.wr_rst_n(rst_n);
  dut.wr_en(wr_en);
  dut.rd_ptr_sync(rd_ptr);
  dut.fifo_full(full);
  dut.wr_bin_addr(bin_addr);
  dut.wr_grey_addr(grey_addr);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.wr_en(wr_en);
  driver.rd_ptr(rd_ptr);
  driver.full(full);
  driver.bin_addr(bin_addr);
  driver.grey_addr(grey_addr);

  sc_core::sc_fifo<WptrRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<WptrResponse> arch_rsp{"arch_rsp", 4};
  WptrFullArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] WPTR_FULL PAIR PASS\n"
                              : "[sc] WPTR_FULL PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
