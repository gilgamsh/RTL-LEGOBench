// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the read_to_write_pointer_sync companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks the two properties the async FIFO relies on: the output is the
//      input delayed by exactly two write-clock edges, and the asynchronous
//      reset clears both stages immediately.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "read_to_write_pointer_sync_arch.h"
#include "read_to_write_pointer_sync_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::read_to_write_pointer_sync::Params;
using cbb_sc::read_to_write_pointer_sync::PtrSyncRequest;
using cbb_sc::read_to_write_pointer_sync::PtrSyncResponse;
using cbb_sc::read_to_write_pointer_sync::ReadToWritePointerSyncArch;
using cbb_sc::read_to_write_pointer_sync::ReadToWritePointerSyncContractView;
using cbb_sc::read_to_write_pointer_sync::ReadToWritePointerSyncCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kRunCycles = 50;
constexpr int kResetPulse = 2;
constexpr int kDrain = 4;
constexpr int kNumCycles = kResetCycles + kRunCycles + kResetPulse + kDrain;

struct Stim {
  bool rst_n = true;
  std::uint64_t grey = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x9E11u;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }
  for (int n = kResetCycles; n < kResetCycles + kRunCycles; ++n) {
    Stim s;
    s.rst_n = true;
    // A Gray counter sweep plus random jumps, so every pointer bit toggles.
    s.grey = ((n - kResetCycles) < (1 << Params::kPtrWidth))
                 ? static_cast<std::uint64_t>((n - kResetCycles) ^ ((n - kResetCycles) >> 1))
                 : (lcg(state) & Params::kPtrMask);
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + i)].rst_n = false;
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.grey = static_cast<std::uint64_t>(i + 1);
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + kResetPulse + i)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<std::uint64_t> grey{"grey"};
  sc_core::sc_in<std::uint64_t> sync{"sync"};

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
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), 0);
    rst_n.write(stim[0].rst_n);
    grey.write(stim[0].grey);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = sync.read();
      }
      rst_n.write(stim[static_cast<std::size_t>(n)].rst_n);
      grey.write(stim[static_cast<std::size_t>(n)].grey);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = sync.read();

    dump(stim);
    check_contract_view(stim);
    check_delay(stim);
    check_reset(stim);

    std::cout << "[sc] read_to_write_pointer_sync M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " addr_width=" << Params::kAddrWidth
       << " ptr_width=" << Params::kPtrWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %0*llx\n", s.rst_n ? 1 : 0,
                    (Params::kPtrWidth + 3) / 4,
                    static_cast<unsigned long long>(s.grey));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%0*llx\n", (Params::kPtrWidth + 3) / 4,
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    ReadToWritePointerSyncContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      PtrSyncRequest request;
      request.wr_rst_n = stim[static_cast<std::size_t>(n)].rst_n;
      request.rd_grey_addr = stim[static_cast<std::size_t>(n)].grey;
      const PtrSyncResponse expected = view.apply(request);
      expect(outs[static_cast<std::size_t>(n)] == expected.rd_ptr_sync,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // Independent property: with no reset in the last P::kLatency cycles the
  // output equals the input from kLatency-1 cycles earlier.
  void check_delay(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      bool clean = true;
      for (int d = 0; d < Params::kLatency; ++d) {
        const int idx = n - d;
        clean = clean && idx >= 0 && stim[static_cast<std::size_t>(idx)].rst_n;
      }
      if (!clean) {
        continue;
      }
      const std::uint64_t expected =
          stim[static_cast<std::size_t>(n - Params::kLatency + 1)].grey;
      expect(outs[static_cast<std::size_t>(n)] == expected,
             "two-stage delay property violated at cycle " + std::to_string(n));
    }
  }

  void check_reset(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (!stim[static_cast<std::size_t>(n)].rst_n) {
        expect(outs[static_cast<std::size_t>(n)] == 0,
               "output not cleared by asynchronous reset at cycle " + std::to_string(n));
      }
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<PtrSyncRequest> req{"req"};
  sc_core::sc_fifo_in<PtrSyncResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    ReadToWritePointerSyncContractView<> view;
    for (int i = 0; i < 10; ++i) {
      PtrSyncRequest request;
      request.wr_rst_n = true;
      request.rd_grey_addr = static_cast<std::uint64_t>(i * 3);
      req.write(request);
      const PtrSyncResponse got = rsp.read();
      const PtrSyncResponse expected = view.apply(request);
      if (got.rd_ptr_sync != expected.rd_ptr_sync) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] read_to_write_pointer_sync M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<std::uint64_t> grey{"grey"};
  sc_core::sc_signal<std::uint64_t> sync{"sync"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ReadToWritePointerSyncCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst_n(rst_n);
  dut.rd_grey_addr(grey);
  dut.rd_ptr_sync(sync);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.grey(grey);
  driver.sync(sync);

  sc_core::sc_fifo<PtrSyncRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<PtrSyncResponse> arch_rsp{"arch_rsp", 4};
  ReadToWritePointerSyncArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] READ_TO_WRITE_POINTER_SYNC PAIR PASS\n"
                              : "[sc] READ_TO_WRITE_POINTER_SYNC PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
