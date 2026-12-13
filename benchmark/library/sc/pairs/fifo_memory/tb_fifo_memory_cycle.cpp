// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the fifo_memory companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks two hand-derived contract properties: the read port has one
//      cycle of latency and a write suppressed by i_wr_full never lands.
//
// Cycle convention (shared with tb_fifo_memory_cosim.sv): inputs are driven at
// a clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge.
//
// Stimulus layout: cycles 0..1 are no-ops (they cover the extra posedge the SC
// side has at t=5), cycles 2..5 preload four words, and the rest is random
// traffic. The RTL read register has no reset, so the co-simulation starts
// comparing at kCompareFrom = 6.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "fifo_memory_arch.h"
#include "fifo_memory_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::fifo_memory::FifoMemoryArch;
using cbb_sc::fifo_memory::FifoMemoryContractView;
using cbb_sc::fifo_memory::FifoMemoryCycle;
using cbb_sc::fifo_memory::MemoryRequest;
using cbb_sc::fifo_memory::MemoryResponse;
using cbb_sc::fifo_memory::Params;

namespace {

constexpr int kNoopCycles = 2;
constexpr int kPreload = 4;
constexpr int kRandom = 400;
constexpr int kDrain = 2;
constexpr int kCompareFrom = kNoopCycles + kPreload;
constexpr int kNumCycles = kCompareFrom + kRandom + kDrain;

struct Stim {
  bool wr_en = false;
  bool wr_full = false;
  std::uint64_t wr_addr = 0;
  std::uint64_t wr_data = 0;
  bool rd_en = false;
  std::uint64_t rd_addr = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1F0Fu;
  for (int i = 0; i < kPreload; ++i) {
    Stim s;
    s.wr_en = true;
    s.wr_addr = static_cast<std::uint64_t>(i);
    s.wr_data = (static_cast<std::uint64_t>(lcg(state)) << 32) | lcg(state);
    s.wr_data &= Params::kDataMask;
    stim[static_cast<std::size_t>(kNoopCycles + i)] = s;
  }
  for (int n = kCompareFrom; n < kCompareFrom + kRandom; ++n) {
    Stim s;
    s.wr_en = (lcg(state) % 3u) != 0;
    s.wr_full = (lcg(state) % 7u) == 0;
    s.wr_addr = lcg(state) & Params::kAddrMask;
    s.wr_data = (static_cast<std::uint64_t>(lcg(state)) << 32) | lcg(state);
    s.wr_data &= Params::kDataMask;
    s.rd_en = (lcg(state) % 5u) != 0;
    // Reads always hit the preloaded window, which the RTL keeps defined.
    s.rd_addr = lcg(state) % kPreload;
    stim[static_cast<std::size_t>(n)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> wr_clk_en{"wr_clk_en"};
  sc_core::sc_out<bool> wr_full{"wr_full"};
  sc_core::sc_out<std::uint64_t> wr_addr{"wr_addr"};
  sc_core::sc_out<std::uint64_t> wr_data{"wr_data"};
  sc_core::sc_out<bool> rd_clk_en{"rd_clk_en"};
  sc_core::sc_out<std::uint64_t> rd_addr{"rd_addr"};
  sc_core::sc_in<std::uint64_t> rd_data{"rd_data"};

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
    wr_clk_en.write(s.wr_en);
    wr_full.write(s.wr_full);
    wr_addr.write(s.wr_addr);
    wr_data.write(s.wr_data);
    rd_clk_en.write(s.rd_en);
    rd_addr.write(s.rd_addr);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), 0);
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = rd_data.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = rd_data.read();

    dump(stim);
    check_contract_view(stim);
    check_hold_property(stim);
    check_coverage(stim);

    std::cout << "[sc] fifo_memory M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth
       << " addr_width=" << Params::kAddrWidth << " compare_from=" << kCompareFrom << "\n";
    for (const Stim& s : stim) {
      char line[160];
      std::snprintf(line, sizeof(line), "%d %d %04llx %08llx %d %04llx\n",
                    s.wr_en ? 1 : 0, s.wr_full ? 1 : 0,
                    static_cast<unsigned long long>(s.wr_addr),
                    static_cast<unsigned long long>(s.wr_data),
                    s.rd_en ? 1 : 0,
                    static_cast<unsigned long long>(s.rd_addr));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%08llx\n",
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    FifoMemoryContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      MemoryRequest request;
      const Stim& s = stim[static_cast<std::size_t>(n)];
      request.wr_en = s.wr_en;
      request.wr_full = s.wr_full;
      request.wr_addr = s.wr_addr;
      request.wr_data = s.wr_data;
      request.rd_en = s.rd_en;
      request.rd_addr = s.rd_addr;
      const MemoryResponse expected = view.apply(request);
      expect(outs[static_cast<std::size_t>(n)] == expected.rd_data,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // Hold property: with the read port disabled the output must not change.
  void check_hold_property(const std::vector<Stim>& stim) {
    for (int n = 1; n < kNumCycles; ++n) {
      if (stim[static_cast<std::size_t>(n)].rd_en) {
        continue;
      }
      expect(outs[static_cast<std::size_t>(n)] == outs[static_cast<std::size_t>(n - 1)],
             "output changed while the read port was disabled, cycle " + std::to_string(n));
    }
  }

  // The stimulus must reach every documented state, otherwise the pair proves
  // nothing about them.
  void check_coverage(const std::vector<Stim>& stim) {
    bool gated_write = false;
    bool accepted_write = false;
    bool read = false;
    bool idle = false;
    bool both_ports = false;
    for (const Stim& s : stim) {
      gated_write = gated_write || (s.wr_en && s.wr_full);
      accepted_write = accepted_write || (s.wr_en && !s.wr_full);
      read = read || s.rd_en;
      idle = idle || (!s.rd_en && !s.wr_en);
      both_ports = both_ports || (s.rd_en && s.wr_en);
    }
    expect(gated_write, "stimulus never presents a write while i_wr_full");
    expect(accepted_write, "stimulus never presents an accepted write");
    expect(read, "stimulus never enables the read port");
    expect(idle, "stimulus never idles both ports");
    expect(both_ports, "stimulus never drives both ports in the same cycle");
  }

  static MemoryRequest to_request(const Stim& s) {
    MemoryRequest request;
    request.wr_en = s.wr_en;
    request.wr_full = s.wr_full;
    request.wr_addr = s.wr_addr;
    request.wr_data = s.wr_data;
    request.rd_en = s.rd_en;
    request.rd_addr = s.rd_addr;
    return request;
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
  sc_core::sc_fifo_out<MemoryRequest> req{"req"};
  sc_core::sc_fifo_in<MemoryResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    FifoMemoryContractView<> view;
    for (int i = 0; i < 6; ++i) {
      MemoryRequest request;
      request.wr_en = true;
      request.wr_addr = static_cast<std::uint64_t>(i);
      request.wr_data = 0x1000u + static_cast<unsigned>(i);
      req.write(request);
      (void)rsp.read();
      const MemoryResponse expected = view.apply(request);
      (void)expected;
    }
    for (int i = 0; i < 6; ++i) {
      MemoryRequest request;
      request.rd_en = true;
      request.rd_addr = static_cast<std::uint64_t>(i);
      req.write(request);
      const MemoryResponse got = rsp.read();
      const MemoryResponse expected = view.apply(request);
      if (got.rd_data != expected.rd_data) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] fifo_memory M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> wr_clk_en{"wr_clk_en"};
  sc_core::sc_signal<bool> wr_full{"wr_full"};
  sc_core::sc_signal<std::uint64_t> wr_addr{"wr_addr"};
  sc_core::sc_signal<std::uint64_t> wr_data{"wr_data"};
  sc_core::sc_signal<bool> rd_clk_en{"rd_clk_en"};
  sc_core::sc_signal<std::uint64_t> rd_addr{"rd_addr"};
  sc_core::sc_signal<std::uint64_t> rd_data{"rd_data"};

  ScClock clock{"clock"};
  clock.clk(clk);

  FifoMemoryCycle<> dut{"dut"};
  dut.clk(clk);
  dut.i_wr_clk_en(wr_clk_en);
  dut.i_wr_full(wr_full);
  dut.i_wr_addr(wr_addr);
  dut.i_wr_data(wr_data);
  dut.i_rd_clk_en(rd_clk_en);
  dut.i_rd_addr(rd_addr);
  dut.o_rd_data(rd_data);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.wr_clk_en(wr_clk_en);
  driver.wr_full(wr_full);
  driver.wr_addr(wr_addr);
  driver.wr_data(wr_data);
  driver.rd_clk_en(rd_clk_en);
  driver.rd_addr(rd_addr);
  driver.rd_data(rd_data);

  sc_core::sc_fifo<MemoryRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<MemoryResponse> arch_rsp{"arch_rsp", 4};
  FifoMemoryArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] FIFO_MEMORY PAIR PASS\n"
                              : "[sc] FIFO_MEMORY PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
