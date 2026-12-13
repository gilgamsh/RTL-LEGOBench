// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the column_selector companion pair.
//
//   1. sweeps data/selector combinations and dumps build/stim.txt +
//      build/sc_out.txt for the RTL co-simulation;
//   2. checks M_P against M_A on every vector;
//   3. checks an independent property: the four output words are a permutation
//      of the four input words, so a pass says something about the module and
//      not only about M_P matching M_A.
//
// The module is combinational; the harness still paces with a 10 ns clock so
// every pair shares one convention.
#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "column_selector_arch.h"
#include "column_selector_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::column_selector::ColumnSelectorContractView;
using cbb_sc::column_selector::ColumnSelectorCycle;
using cbb_sc::column_selector::Params;
using cbb_sc::column_selector::SelectRequest;

namespace {

// One vector per (data pattern, selector) pair, plus an out-of-range selector.
std::vector<std::uint64_t> build_data() {
  return {0x00000000ull, 0xFFFFFFFFull, 0x01020304ull, 0xA5C3F00Dull, 0xDEADBEEFull,
          0x00FF00FFull, 0x12345678ull, 0x80706050ull};
}

constexpr int kSelectors = 8;  // 0..3 valid, 4..7 exercise the index masking

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<std::uint64_t> i_data{"i_data"};
  sc_core::sc_out<std::uint64_t> i_col_sel{"i_col_sel"};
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
  std::vector<std::uint64_t> data_in;
  std::vector<std::uint64_t> selectors;
  std::vector<std::uint64_t> outs;

  void run() {
    const std::vector<std::uint64_t> patterns = build_data();
    for (std::uint64_t pattern : patterns) {
      for (int sel = 0; sel < kSelectors; ++sel) {
        data_in.push_back(pattern);
        selectors.push_back(static_cast<std::uint64_t>(sel));
      }
    }
    outs.assign(data_in.size(), 0);

    i_data.write(data_in[0]);
    i_col_sel.write(selectors[0]);
    for (std::size_t n = 0; n < data_in.size(); ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[n - 1] = o_data.read();
      }
      i_data.write(data_in[n]);
      i_col_sel.write(selectors[n]);
    }
    wait(clk.negedge_event());
    outs[data_in.size() - 1] = o_data.read();

    dump();
    check_contract_view();
    check_permutation();

    std::cout << "[sc] column_selector M_P: " << failures << " failure(s)\n";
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
    sf << "# cycles=" << data_in.size() << " word_bits=" << Params::kWordBits
       << " columns=" << Params::kColumns << '\n';
    for (std::size_t n = 0; n < data_in.size(); ++n) {
      char line[48];
      std::snprintf(line, sizeof(line), "%08llx %llx\n",
                    static_cast<unsigned long long>(data_in[n]),
                    static_cast<unsigned long long>(selectors[n]));
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << outs.size() << '\n';
    for (std::uint64_t value : outs) {
      char line[16];
      std::snprintf(line, sizeof(line), "%02llx\n",
                    static_cast<unsigned long long>(value));
      of << line;
    }
  }

  void check_contract_view() {
    for (std::size_t n = 0; n < data_in.size(); ++n) {
      SelectRequest request;
      request.data = data_in[n];
      request.col_sel = selectors[n];
      const std::uint64_t expected = ColumnSelectorContractView<>::apply(request).data;
      if (outs[n] != expected) {
        char line[160];
        std::snprintf(line, sizeof(line),
                      "M_A/M_P mismatch at vector %zu: data=0x%08llx sel=%llu m_p=0x%02llx "
                      "m_a=0x%02llx",
                      n, static_cast<unsigned long long>(data_in[n]),
                      static_cast<unsigned long long>(selectors[n]),
                      static_cast<unsigned long long>(outs[n]),
                      static_cast<unsigned long long>(expected));
        expect(false, line);
      }
    }
  }

  // Independent oracle: selecting each of the four columns in turn must
  // reproduce the packed input, most significant word first.
  void check_permutation() {
    for (std::size_t base = 0; base + Params::kColumns <= data_in.size(); base += kSelectors) {
      std::uint64_t repacked = 0;
      for (int col = 0; col < Params::kColumns; ++col) {
        repacked = (repacked << Params::kWordBits) |
                   (outs[base + static_cast<std::size_t>(col)] & Params::kWordMask);
      }
      if (repacked != (data_in[base] & Params::kDataMask)) {
        char line[160];
        std::snprintf(line, sizeof(line),
                      "columns do not repack to the input at vector %zu: got 0x%08llx "
                      "want 0x%08llx",
                      base, static_cast<unsigned long long>(repacked),
                      static_cast<unsigned long long>(data_in[base] & Params::kDataMask));
        expect(false, line);
      }
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<std::uint64_t> i_data;
  sc_core::sc_signal<std::uint64_t> i_col_sel;
  sc_core::sc_signal<std::uint64_t> o_data;

  ScClock clock("clock");
  ColumnSelectorCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.i_data(i_data);
  dut.i_col_sel(i_col_sel);
  dut.o_data(o_data);
  driver.clk(clk);
  driver.i_data(i_data);
  driver.i_col_sel(i_col_sel);
  driver.o_data(o_data);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
