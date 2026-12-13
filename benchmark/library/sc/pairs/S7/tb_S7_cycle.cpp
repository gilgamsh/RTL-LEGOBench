// SPDX-License-Identifier: MIT
//
// Testbench for the S7 companion pair.
//
//   1. sweeps all 64 inputs (ascending, then descending) into the M_P
//      companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract table on every cycle;
//   3. exercises the M_A wrapper end to end.
//
// The module is combinational, so the clock only fixes the sampling
// convention shared with tb_S7_cosim.sv: inputs change at a clk negedge
// and the output is recorded at the next negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "S7_arch.h"
#include "S7_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::S7::S7Arch;
using cbb_sc::S7::S7ContractView;
using cbb_sc::S7::S7Cycle;
using cbb_sc::S7::Params;

namespace {

constexpr int kSweep = 1 << Params::kInWidth;
constexpr int kNumCycles = 2 * kSweep + 4;

std::uint64_t stim_at(int n) {
  if (n < kSweep) return static_cast<std::uint64_t>(n);
  if (n < 2 * kSweep) return static_cast<std::uint64_t>(2 * kSweep - 1 - n);
  return static_cast<std::uint64_t>(n * 7);
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<std::uint64_t> i_data{"i_data"};
  sc_core::sc_in<std::uint64_t> o_data{"o_data"};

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
    outs_.assign(static_cast<std::size_t>(kNumCycles), 0);

    i_data.write(stim_at(0));
    for (int n = 1; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      record(static_cast<std::size_t>(n - 1));
      i_data.write(stim_at(n));
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump();
    check_contract_view();
    std::cout << "[sc] S7 M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) { outs_[index] = o_data.read(); }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " in_width=" << Params::kInWidth << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[16];
      std::snprintf(line, sizeof(line), "%02llx\n",
                    static_cast<unsigned long long>(stim_at(n)));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[16];
      std::snprintf(line, sizeof(line), "%x\n",
                    static_cast<unsigned>(outs_[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const std::uint64_t expected = S7ContractView<>::apply(stim_at(n));
      expect(outs_[static_cast<std::size_t>(n)] == expected,
             "M_A/M_P mismatch at cycle " + std::to_string(n) + ": m_p=" +
                 std::to_string(outs_[static_cast<std::size_t>(n)]) + " m_a=" +
                 std::to_string(expected));
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs_;
};

// Drives the M_A wrapper module so the pair is not just header-only.
SC_MODULE(WrapperCheck) {
  sc_core::sc_signal<std::uint64_t> in{"in"};
  sc_core::sc_signal<std::uint64_t> out{"out"};
  S7Arch<> arch{"arch"};
  int failures = 0;

  SC_HAS_PROCESS(WrapperCheck);
  explicit WrapperCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    arch.i_data(in);
    arch.o_data(out);
    SC_THREAD(run);
  }

 private:
  void run() {
    for (int i = 0; i < kSweep; ++i) {
      in.write(static_cast<std::uint64_t>(i));
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      if (out.read() != S7ContractView<>::apply(static_cast<std::uint64_t>(i))) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper module mismatch at " << i << "\n";
      }
    }
    std::cout << "[sc] S7 M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<std::uint64_t> i_data{"i_data"};
  sc_core::sc_signal<std::uint64_t> o_data{"o_data"};

  ScClock clock{"clock"};
  clock.clk(clk);

  S7Cycle<> dut{"dut"};
  dut.i_data(i_data);
  dut.o_data(o_data);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_data(i_data);
  driver.o_data(o_data);

  WrapperCheck wrapper_check{"wrapper_check"};

  sc_core::sc_start();
  const int failures = driver.failures + wrapper_check.failures;
  std::cout << (failures == 0 ? "[sc] S7 PAIR PASS\n"
                              : "[sc] S7 PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
