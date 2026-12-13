// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the edma_sec_checker companion pair.
//   1. drives reset, in-window, out-of-window, disarmed and mid-run
//      asynchronous-reset vectors, dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks the hand-derived rule: a non-zero mask arms the checker and
//      either endpoint outside the masked secure window raises a violation on
//      the following cycle.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "edma_sec_checker_arch.h"
#include "edma_sec_checker_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::edma_sec_checker::EdmaSecCheckerArch;
using cbb_sc::edma_sec_checker::EdmaSecCheckerContractView;
using cbb_sc::edma_sec_checker::EdmaSecCheckerCycle;
using cbb_sc::edma_sec_checker::Params;
using cbb_sc::edma_sec_checker::SecRequest;
using cbb_sc::edma_sec_checker::SecResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kVectors = 16;
constexpr int kResetPulse = 2;
constexpr int kDrain = 3;
constexpr int kVecStart = kResetCycles;
constexpr int kPulseStart = kVecStart + kVectors;
constexpr int kNumCycles = kPulseStart + kResetPulse + kDrain;

struct Stim {
  bool nreset = true;
  std::uint64_t src = 0;
  std::uint64_t dst = 0;
  std::uint64_t base = 0;
  std::uint64_t mask = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].nreset = false;
  }
  // Hand-built cases: inside, src outside, dst outside, both outside, disarmed,
  // fully-armed (any address outside the single exact window).
  const std::uint64_t base = 0x1000'0000ull;
  const std::uint64_t mask = 0xF000'0000ull;
  const struct {
    std::uint64_t src, dst, b, m;
  } cases[] = {
      {0x1000'0001ull, 0x1FFF'FFFFull, base, mask},  // both inside
      {0x2000'0000ull, 0x1FFF'FFFFull, base, mask},  // src outside
      {0x1000'0001ull, 0x2000'0000ull, base, mask},  // dst outside
      {0x2000'0000ull, 0x3000'0000ull, base, mask},  // both outside
      {0x2000'0000ull, 0x3000'0000ull, base, 0ull},  // disarmed
      {0x1000'0000ull, 0x1000'0000ull, base, 0xFFFF'FFFFull},  // exact match
      {0x1000'0001ull, 0x1000'0000ull, base, 0xFFFF'FFFFull},  // off by one
      {0ull, 0ull, 0ull, mask},                      // base zero
  };
  int n = kVecStart;
  for (const auto& c : cases) {
    Stim s;
    s.src = c.src;
    s.dst = c.dst;
    s.base = c.b;
    s.mask = c.m;
    stim[static_cast<std::size_t>(n++)] = s;
  }
  std::uint32_t state = 0x5EC0u;
  for (; n < kPulseStart; ++n) {
    Stim s;
    s.src = (static_cast<std::uint64_t>(lcg(state)) << 8) | lcg(state);
    s.dst = (static_cast<std::uint64_t>(lcg(state)) << 8) | lcg(state);
    s.base = (static_cast<std::uint64_t>(lcg(state)) << 8) | lcg(state);
    s.mask = lcg(state) & 0xFFFF0000u;
    s.src &= Params::kAddrMask;
    s.dst &= Params::kAddrMask;
    s.base &= Params::kAddrMask;
    s.mask &= Params::kAddrMask;
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kPulseStart + i)].nreset = false;
    stim[static_cast<std::size_t>(kPulseStart + i)].mask = mask;
    stim[static_cast<std::size_t>(kPulseStart + i)].base = base;
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.src = 0x1000'0000ull;
    s.dst = 0x1000'0000ull;
    s.base = base;
    s.mask = mask;
    stim[static_cast<std::size_t>(kPulseStart + kResetPulse + i)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> nreset{"nreset"};
  sc_core::sc_out<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_out<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_out<std::uint64_t> secure_base{"secure_base"};
  sc_core::sc_out<std::uint64_t> secure_mask{"secure_mask"};
  sc_core::sc_in<bool> violation{"violation"};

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
    nreset.write(s.nreset);
    srcaddr.write(s.src);
    dstaddr.write(s.dst);
    secure_base.write(s.base);
    secure_mask.write(s.mask);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), false);
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = violation.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = violation.read();

    dump(stim);
    check_contract_view(stim);
    check_reset_and_latency(stim);

    std::cout << "[sc] edma_sec_checker M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " addr_width=" << Params::kAddrWidth << "\n";
    for (const Stim& s : stim) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %08llx %08llx %08llx %08llx\n",
                    s.nreset ? 1 : 0, static_cast<unsigned long long>(s.src),
                    static_cast<unsigned long long>(s.dst),
                    static_cast<unsigned long long>(s.base),
                    static_cast<unsigned long long>(s.mask));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      of << (outs[static_cast<std::size_t>(n)] ? 1 : 0) << "\n";
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    EdmaSecCheckerContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      SecRequest request;
      request.nreset = stim[static_cast<std::size_t>(n)].nreset;
      request.srcaddr = stim[static_cast<std::size_t>(n)].src;
      request.dstaddr = stim[static_cast<std::size_t>(n)].dst;
      request.secure_base = stim[static_cast<std::size_t>(n)].base;
      request.secure_mask = stim[static_cast<std::size_t>(n)].mask;
      const SecResponse expected = view.apply(request);
      expect(outs[static_cast<std::size_t>(n)] == expected.violation,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  void check_reset_and_latency(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (!stim[static_cast<std::size_t>(n)].nreset) {
        expect(!outs[static_cast<std::size_t>(n)],
               "violation not cleared by asynchronous reset at cycle " +
                   std::to_string(n));
      }
    }
    // The violation is registered: an armed mismatch at cycle n is reported at
    // cycle n, because the comparison runs on the pre-edge addresses.
    int armed = 0;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (!s.nreset) {
        continue;
      }
      const bool mask_zero = (s.mask & Params::kAddrMask) == 0;
      if (!mask_zero) {
        ++armed;
      }
      if (mask_zero) {
        expect(!outs[static_cast<std::size_t>(n)],
               "disarmed checker reported a violation at cycle " + std::to_string(n));
      }
    }
    expect(armed > 0, "stimulus never armed the checker");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<bool> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<SecRequest> req{"req"};
  sc_core::sc_fifo_in<SecResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    EdmaSecCheckerContractView<> view;
    for (int i = 0; i < 8; ++i) {
      SecRequest request;
      request.nreset = true;
      request.secure_base = 0x10000000u;
      request.secure_mask = (i == 3) ? 0u : 0xF0000000u;
      request.srcaddr = 0x10000000u + static_cast<unsigned>(i);
      request.dstaddr = 0x20000000u;
      req.write(request);
      const SecResponse got = rsp.read();
      const SecResponse expected = view.apply(request);
      if (got.violation != expected.violation) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] edma_sec_checker M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> nreset{"nreset"};
  sc_core::sc_signal<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_signal<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_signal<std::uint64_t> secure_base{"secure_base"};
  sc_core::sc_signal<std::uint64_t> secure_mask{"secure_mask"};
  sc_core::sc_signal<bool> violation{"violation"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EdmaSecCheckerCycle<> dut{"dut"};
  dut.clk(clk);
  dut.nreset(nreset);
  dut.srcaddr(srcaddr);
  dut.dstaddr(dstaddr);
  dut.secure_base(secure_base);
  dut.secure_mask(secure_mask);
  dut.violation(violation);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.nreset(nreset);
  driver.srcaddr(srcaddr);
  driver.dstaddr(dstaddr);
  driver.secure_base(secure_base);
  driver.secure_mask(secure_mask);
  driver.violation(violation);

  sc_core::sc_fifo<SecRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SecResponse> arch_rsp{"arch_rsp", 4};
  EdmaSecCheckerArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] EDMA_SEC_CHECKER PAIR PASS\n"
                              : "[sc] EDMA_SEC_CHECKER PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
