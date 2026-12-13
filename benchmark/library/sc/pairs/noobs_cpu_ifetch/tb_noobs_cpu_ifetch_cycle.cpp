// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the noobs_cpu_ifetch companion pair.
//
//   1. drives a fetch sequence (straight-line, branch, return, and stalled
//      cycles) and dumps build/stim.txt + build/sc_out.txt for the RTL
//      co-simulation;
//   2. checks M_P against M_A: the PC must follow the contract's next-address
//      function and `inst_addr` must be the address the contract names;
//   3. checks an independent property of a fetch unit: while `ifetch_en` is low
//      the PC must not move and `inst_o` must hold, and `next_addr` is always
//      `PC + 1`.
//
// Note the RTL's reset is SYNCHRONOUS (sampled inside the clocked block), unlike
// every other module in this library.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "noobs_cpu_ifetch_arch.h"
#include "noobs_cpu_ifetch_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::noobs_cpu_ifetch::FetchRequest;
using cbb_sc::noobs_cpu_ifetch::IfetchContractView;
using cbb_sc::noobs_cpu_ifetch::IfetchCycle;
using cbb_sc::noobs_cpu_ifetch::Params;

namespace {

constexpr int kResetCycles = 4;
constexpr int kTail = 4;

struct Stim {
  bool reset = true;
  bool fetch_en = false;
  bool branch = false;
  bool ret_addr_en = false;
  std::uint64_t inst = 0;
  std::uint64_t tgt = 0;
  std::uint64_t ret = 0;
};

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim;
  for (int i = 0; i < kResetCycles; ++i) {
    stim.push_back(Stim{});  // reset held
  }

  // Straight-line fetch: four instructions at PC 0..3.
  const std::uint8_t program[] = {0x11, 0x22, 0x33, 0x44};
  for (std::uint8_t inst : program) {
    Stim s;
    s.reset = true;
    s.fetch_en = true;
    s.inst = inst;
    stim.push_back(s);
  }

  // Stalled cycles: the PC must freeze and the instruction must hold.
  for (int i = 0; i < 3; ++i) {
    Stim s;
    s.reset = true;
    s.fetch_en = false;
    s.inst = 0xEE;  // must be ignored while stalled
    stim.push_back(s);
  }

  // A taken branch to 0x30.
  {
    Stim s;
    s.reset = true;
    s.fetch_en = true;
    s.branch = true;
    s.tgt = 0x30;
    s.inst = 0x55;
    stim.push_back(s);
  }

  // Fetch two more instructions after the branch.
  for (std::uint8_t inst : {std::uint8_t{0x66}, std::uint8_t{0x77}}) {
    Stim s;
    s.reset = true;
    s.fetch_en = true;
    s.inst = inst;
    stim.push_back(s);
  }

  // A return to 0x100.
  {
    Stim s;
    s.reset = true;
    s.fetch_en = true;
    s.ret_addr_en = true;
    s.ret = 0x100;
    s.inst = 0x88;
    stim.push_back(s);
  }

  // Branch while not fetching: the RTL gates the PC update on ifetch_en, so the
  // branch must be ignored.
  {
    Stim s;
    s.reset = true;
    s.fetch_en = false;
    s.branch = true;
    s.tgt = 0x7FF;
    s.inst = 0x99;
    stim.push_back(s);
  }

  // One more fetch, then a synchronous reset pulse.
  {
    Stim s;
    s.reset = true;
    s.fetch_en = true;
    s.inst = 0xAA;
    stim.push_back(s);
  }
  for (int i = 0; i < 2; ++i) {
    stim.push_back(Stim{});  // reset
  }
  for (int i = 0; i < kTail; ++i) {
    Stim s;
    s.reset = true;
    s.fetch_en = true;
    s.inst = 0xBB;
    stim.push_back(s);
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> reset{"reset_"};
  sc_core::sc_out<bool> branch{"branch"};
  sc_core::sc_out<std::uint64_t> ret_addr{"ret_addr"};
  sc_core::sc_out<bool> ret_addr_en{"ret_addr_en"};
  sc_core::sc_out<bool> ifetch_en{"ifetch_en"};
  sc_core::sc_out<std::uint64_t> inst_i{"inst_i"};
  sc_core::sc_out<std::uint64_t> tgt_addr{"tgt_addr"};
  sc_core::sc_in<std::uint64_t> inst_o{"inst_o"};
  sc_core::sc_in<bool> idecode_en{"idecode_en"};
  sc_core::sc_in<std::uint64_t> inst_addr{"inst_addr"};
  sc_core::sc_in<std::uint64_t> next_addr{"next_addr"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  std::vector<std::uint64_t> outs_inst;
  std::vector<bool> outs_en;
  std::vector<std::uint64_t> outs_inst_addr;
  std::vector<std::uint64_t> outs_next_addr;
  std::vector<Stim> stim_;

  void run() {
    stim_ = build_stimulus();
    const std::size_t n_cycles = stim_.size();
    outs_inst.assign(n_cycles, 0);
    outs_en.assign(n_cycles, false);
    outs_inst_addr.assign(n_cycles, 0);
    outs_next_addr.assign(n_cycles, 0);

    auto drive = [&](const Stim& s) {
      reset.write(s.reset);
      branch.write(s.branch);
      ret_addr.write(s.ret);
      ret_addr_en.write(s.ret_addr_en);
      ifetch_en.write(s.fetch_en);
      inst_i.write(s.inst);
      tgt_addr.write(s.tgt);
    };
    drive(stim_[0]);
    for (std::size_t n = 0; n < n_cycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs_inst[n - 1] = inst_o.read();
        outs_en[n - 1] = idecode_en.read();
        outs_inst_addr[n - 1] = inst_addr.read();
        outs_next_addr[n - 1] = next_addr.read();
      }
      drive(stim_[n]);
    }
    wait(clk.negedge_event());
    outs_inst[n_cycles - 1] = inst_o.read();
    outs_en[n_cycles - 1] = idecode_en.read();
    outs_inst_addr[n_cycles - 1] = inst_addr.read();
    outs_next_addr[n_cycles - 1] = next_addr.read();

    dump();
    check_contract_view();
    check_stall_and_increment();

    std::cout << "[sc] noobs_cpu_ifetch M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void expect(bool condition, const std::string& message) {
    if (!condition) {
      ++failures;
      std::cout << "[sc] FAIL: " << message << "\n";
    }
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim_.size() << " addr_bits=" << Params::kAddrBits
       << " inst_bits=" << Params::kInstBits << '\n';
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d %02llx %03llx %03llx\n",
                    s.reset ? 1 : 0, s.fetch_en ? 1 : 0, s.branch ? 1 : 0,
                    s.ret_addr_en ? 1 : 0, static_cast<unsigned long long>(s.inst),
                    static_cast<unsigned long long>(s.tgt),
                    static_cast<unsigned long long>(s.ret));
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << stim_.size() << '\n';
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%02llx %d %03llx %03llx\n",
                    static_cast<unsigned long long>(outs_inst[n]), outs_en[n] ? 1 : 0,
                    static_cast<unsigned long long>(outs_inst_addr[n]),
                    static_cast<unsigned long long>(outs_next_addr[n]));
      of << line;
    }
  }

  // M_A/M_P agreement. The harness records the state that results from sampling
  // stim[n], so the reference is advanced in lockstep and each cycle is checked
  // against the state that produced it.
  void check_contract_view() {
    std::uint64_t pc = 0;
    std::uint64_t inst_reg = 0;
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const Stim& s = stim_[n];
      if (!s.reset) {
        // Synchronous reset: the sampled cycle clears the registers.
        pc = 0;
        inst_reg = 0;
        expect(outs_inst[n] == 0, "inst_o not cleared by reset at cycle " +
                                      std::to_string(n));
        expect(!outs_en[n], "idecode_en not cleared by reset at cycle " +
                                std::to_string(n));
        continue;
      }

      FetchRequest request;
      request.pc = pc;
      request.fetch_en = s.fetch_en;
      request.branch = s.branch;
      request.ret_addr_en = s.ret_addr_en;
      request.tgt_addr = s.tgt;
      request.ret_addr = s.ret;
      const auto expected = IfetchContractView<>::apply(request);

      // `inst` is combinational: a fetch cycle passes inst_i through, otherwise
      // the previous register holds.
      const std::uint64_t expected_inst =
          s.fetch_en ? (s.inst & Params::kInstMask) : inst_reg;

      if (outs_inst[n] != expected_inst) {
        char line[160];
        std::snprintf(line, sizeof(line),
                      "M_A/M_P inst_o mismatch at cycle %zu: m_p=0x%02llx m_a=0x%02llx",
                      n, static_cast<unsigned long long>(outs_inst[n]),
                      static_cast<unsigned long long>(expected_inst));
        expect(false, line);
      }
      if (outs_en[n] != s.fetch_en) {
        expect(false, "idecode_en mismatch at cycle " + std::to_string(n));
      }
      if (outs_inst_addr[n] != expected.inst_addr) {
        char line[160];
        std::snprintf(line, sizeof(line),
                      "M_A/M_P inst_addr mismatch at cycle %zu: m_p=0x%03llx m_a=0x%03llx",
                      n, static_cast<unsigned long long>(outs_inst_addr[n]),
                      static_cast<unsigned long long>(expected.inst_addr));
        expect(false, line);
      }
      // next_addr is PC + 1, combinational on the committed PC.
      const std::uint64_t expected_next = (expected.next_pc + 1) & Params::kAddrMask;
      if (outs_next_addr[n] != expected_next) {
        char line[160];
        std::snprintf(line, sizeof(line),
                      "M_A/M_P next_addr mismatch at cycle %zu: m_p=0x%03llx m_a=0x%03llx",
                      n, static_cast<unsigned long long>(outs_next_addr[n]),
                      static_cast<unsigned long long>(expected_next));
        expect(false, line);
      }

      pc = expected.next_pc;
      inst_reg = expected_inst;
    }
  }

  // Independent properties of a fetch unit: a stall freezes the PC and holds the
  // instruction, and an injected inst_i must not leak through while stalled.
  void check_stall_and_increment() {
    std::uint64_t pc = 0;
    std::uint64_t inst_reg = 0;
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const Stim& s = stim_[n];
      if (!s.reset) {
        pc = 0;
        inst_reg = 0;
        continue;
      }
      if (!s.fetch_en) {
        // The PC register is not written, so it must still be the old value.
        if (outs_next_addr[n] != ((pc + 1) & Params::kAddrMask)) {
          expect(false, "PC moved during a stalled cycle at " + std::to_string(n));
        }
        if (outs_inst[n] != inst_reg) {
          expect(false, "inst_o changed during a stalled cycle at " +
                            std::to_string(n));
        }
      }
      if (s.fetch_en) {
        pc = (s.branch ? ((s.tgt + 1) & Params::kAddrMask)
                       : (s.ret_addr_en ? (s.ret & Params::kAddrMask)
                                        : ((pc + 1) & Params::kAddrMask)));
        inst_reg = s.inst & Params::kInstMask;
      }
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<bool> reset;
  sc_core::sc_signal<bool> branch;
  sc_core::sc_signal<std::uint64_t> ret_addr;
  sc_core::sc_signal<bool> ret_addr_en;
  sc_core::sc_signal<bool> ifetch_en;
  sc_core::sc_signal<std::uint64_t> inst_i;
  sc_core::sc_signal<std::uint64_t> tgt_addr;
  sc_core::sc_signal<std::uint64_t> inst_o;
  sc_core::sc_signal<bool> idecode_en;
  sc_core::sc_signal<std::uint64_t> inst_addr;
  sc_core::sc_signal<std::uint64_t> next_addr;

  ScClock clock("clock");
  IfetchCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.clk(clk);
  dut.reset(reset);
  dut.branch(branch);
  dut.ret_addr(ret_addr);
  dut.ret_addr_en(ret_addr_en);
  dut.ifetch_en(ifetch_en);
  dut.inst_i(inst_i);
  dut.tgt_addr(tgt_addr);
  dut.inst_o(inst_o);
  dut.idecode_en(idecode_en);
  dut.inst_addr(inst_addr);
  dut.next_addr(next_addr);
  driver.clk(clk);
  driver.reset(reset);
  driver.branch(branch);
  driver.ret_addr(ret_addr);
  driver.ret_addr_en(ret_addr_en);
  driver.ifetch_en(ifetch_en);
  driver.inst_i(inst_i);
  driver.tgt_addr(tgt_addr);
  driver.inst_o(inst_o);
  driver.idecode_en(idecode_en);
  driver.inst_addr(inst_addr);
  driver.next_addr(next_addr);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
