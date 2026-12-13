// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the sbox companion pair.
//
//   1. sweeps all 256 inputs, drives M_P and dumps build/stim.txt +
//      build/sc_out.txt for the RTL co-simulation;
//   2. checks M_P against M_A on every input;
//   3. checks an independent property of the table: the AES S-box is a
//      permutation, so a passing run says something about the table itself and
//      not only about M_P matching M_A.
//
// Cycle convention: the harness still paces with a 10 ns clock so every pair
// shares one convention, but the module itself is combinational.
#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "aes_tables.h"
#include "sbox_arch.h"
#include "sbox_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::sbox::Params;
using cbb_sc::sbox::SBoxContractView;
using cbb_sc::sbox::SBoxCycle;
using cbb_sc::sbox::SBoxRequest;

namespace {

constexpr int kNumVectors = Params::kEntries;  // exhaustive

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<std::uint8_t> i_data{"i_data"};
  sc_core::sc_in<std::uint8_t> o_data{"o_data"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  std::array<std::uint8_t, kNumVectors> outs{};

  void run() {
    i_data.write(0);
    for (int n = 0; n < kNumVectors; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = o_data.read();
      }
      i_data.write(static_cast<std::uint8_t>(n));
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumVectors - 1)] = o_data.read();

    dump();
    check_contract_view();
    check_permutation();

    std::cout << "[sc] sbox M_P: " << failures << " failure(s)\n";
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
    sf << "# cycles=" << kNumVectors << " width=8\n";
    for (int n = 0; n < kNumVectors; ++n) {
      char line[16];
      std::snprintf(line, sizeof(line), "%02x\n", n);
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumVectors << "\n";
    for (int n = 0; n < kNumVectors; ++n) {
      char line[16];
      std::snprintf(line, sizeof(line), "%02x\n", outs[static_cast<std::size_t>(n)]);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumVectors; ++n) {
      SBoxRequest request;
      request.data = static_cast<std::uint8_t>(n);
      const std::uint8_t expected = SBoxContractView<>::apply(request).data;
      if (outs[static_cast<std::size_t>(n)] != expected) {
        char line[96];
        std::snprintf(line, sizeof(line), "M_A/M_P mismatch at input 0x%02x: m_p=0x%02x m_a=0x%02x",
                      n, outs[static_cast<std::size_t>(n)], expected);
        expect(false, line);
      }
    }
  }

  // Independent oracle: the AES S-box is a bijection on 8-bit values.
  void check_permutation() {
    std::array<bool, 256> seen{};
    for (int n = 0; n < kNumVectors; ++n) {
      const std::uint8_t value = outs[static_cast<std::size_t>(n)];
      if (seen[value]) {
        expect(false, "S-box table is not a permutation (duplicate output)");
        return;
      }
      seen[value] = true;
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<std::uint8_t> i_data;
  sc_core::sc_signal<std::uint8_t> o_data;

  ScClock clock("clock");
  SBoxCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.i_data(i_data);
  dut.o_data(o_data);
  driver.clk(clk);
  driver.i_data(i_data);
  driver.o_data(o_data);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
