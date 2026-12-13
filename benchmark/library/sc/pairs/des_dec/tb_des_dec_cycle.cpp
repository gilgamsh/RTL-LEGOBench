// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the des_dec companion pair.
//
//   1. generates the stimulus, drives M_P, and writes build/stim.txt
//      (inputs per cycle) + build/sc_out.txt (M_P outputs per cycle);
//   2. checks M_P against M_A (the contract view) on held vectors, so the
//      16-stage pipeline must settle on the architectural DES function;
//   3. checks the shared DES core against the FIPS 46-3 known-answer vector, so
//      a passing run is evidence about DES, not just self-consistency.
//
// Cycle convention (shared with tb_des_dec_cosim.sv): inputs are driven at a
// clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "des_common.h"
#include "des_dec_arch.h"
#include "des_dec_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::des::block;
using cbb_sc::des::kKatCiphertext;
using cbb_sc::des::kKatKey;
using cbb_sc::des::kKatPlaintext;
using cbb_sc::des_dec::DesDecCycle;
using cbb_sc::des_dec::Params;

namespace {

constexpr int kResetCycles = 3;
// Each vector is held for at least the pipeline depth, so the last cycle of a
// hold window is a settled architectural result that M_A can be compared to.
constexpr int kHoldCycles = 20;
constexpr int kNumVectors = 6;
constexpr int kBubble = 2;      // i_valid low: stage 1 stalls, later stages shift
constexpr int kDrain = 18;      // i_valid low, pipeline empties
constexpr int kResetPulse = 2;  // trailing asynchronous reset
constexpr int kTail = 2;
constexpr int kNumCycles = kResetCycles + kNumVectors * kHoldCycles + kBubble +
                           kHoldCycles + kDrain + kResetPulse + kTail;

struct Stim {
  bool rst_n = true;
  bool valid = false;
  std::uint64_t data = 0;
  std::uint64_t key = 0;
};

std::uint64_t lcg(std::uint64_t& state) {
  state = state * 6364136223846793005ull + 1442695040888963407ull;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint64_t state = 0xDEC0DE02ull;

  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }

  int cycle = kResetCycles;
  for (int v = 0; v < kNumVectors + 1; ++v) {
    if (v == kNumVectors) {
      cycle += kBubble;  // the bubble cycles keep valid = false
    }
    Stim s;
    s.rst_n = true;
    s.valid = true;
    if (v == 0) {
      // FIPS 46-3 known-answer vector first, so the dump contains it.
      s.data = kKatCiphertext;
      s.key = kKatKey;
    } else {
      s.data = lcg(state);
      s.key = lcg(state);
    }
    for (int h = 0; h < kHoldCycles; ++h) {
      stim[static_cast<std::size_t>(cycle++)] = s;
    }
  }

  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(cycle)].rst_n = false;
    ++cycle;
  }
  for (; cycle < kNumCycles; ++cycle) {
    stim[static_cast<std::size_t>(cycle)].rst_n = true;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_out<bool> i_valid{"i_valid"};
  sc_core::sc_out<std::uint64_t> i_data{"i_data"};
  sc_core::sc_out<std::uint64_t> i_key{"i_key"};
  sc_core::sc_in<bool> o_valid{"o_valid"};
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
  std::vector<std::uint64_t> outs;
  std::vector<bool> out_valids;

  void drive(const Stim& s) {
    rst_async_n.write(s.rst_n);
    i_valid.write(s.valid);
    i_data.write(s.data);
    i_key.write(s.key);
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), 0);
    out_valids.assign(static_cast<std::size_t>(kNumCycles), false);

    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        outs[static_cast<std::size_t>(n - 1)] = o_data.read();
        out_valids[static_cast<std::size_t>(n - 1)] = o_valid.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    outs[static_cast<std::size_t>(kNumCycles - 1)] = o_data.read();
    out_valids[static_cast<std::size_t>(kNumCycles - 1)] = o_valid.read();

    dump(stim);
    check_known_answer();
    check_reference(stim);
    check_reset_pulse(stim);

    std::cout << "[sc] des_dec M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void expect(bool condition, const std::string& message) {
    if (!condition) {
      ++failures;
      std::cout << "[sc] FAIL: " << message << "\n";
    }
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=64 key_width=64 rounds=16\n";
    for (const Stim& s : stim) {
      char line[96];
      std::snprintf(line, sizeof(line), "%d %d %016llx %016llx\n", s.rst_n ? 1 : 0,
                    s.valid ? 1 : 0,
                    static_cast<unsigned long long>(s.data),
                    static_cast<unsigned long long>(s.key));
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%016llx %d\n",
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]),
                    out_valids[static_cast<std::size_t>(n)] ? 1 : 0);
      of << line;
    }
  }

  // Independent oracle: the shared DES core must reproduce FIPS 46-3 in the
  // decrypt direction, and encrypt/decrypt must round-trip.
  void check_known_answer() {
    expect(block(kKatCiphertext, kKatKey, true) == kKatPlaintext,
           "DES core does not invert the FIPS 46-3 known-answer vector");
    bool seen = false;
    for (std::uint64_t value : outs) {
      seen = seen || (value == kKatPlaintext);
    }
    expect(seen, "M_P never produced the known-answer plaintext");
    std::uint64_t state = 0x1234ABCDull;
    for (int i = 0; i < 4; ++i) {
      const std::uint64_t data = lcg(state);
      const std::uint64_t key = lcg(state);
      expect(block(block(data, key, false), key, true) == data,
             "DES encrypt/decrypt round trip failed for data=0x" + std::to_string(data));
    }
  }

  // M_A/M_P agreement: on the last cycle of each hold window the pipeline has
  // settled and must equal the architectural DES function.
  void check_reference(const std::vector<Stim>& stim) {
    for (int v = 0; v < kNumVectors + 1; ++v) {
      const int first = kResetCycles + v * kHoldCycles +
                        (v == kNumVectors ? kBubble : 0);
      const int last = first + kHoldCycles - 1;
      const Stim& s = stim[static_cast<std::size_t>(first)];
      const std::uint64_t expected = block(s.data, s.key, /*decrypt=*/true);
      const std::uint64_t got = outs[static_cast<std::size_t>(last)];
      if (got != expected) {
        char line[200];
        std::snprintf(line, sizeof(line),
                      "M_A/M_P mismatch on vector %d (cycle %d): m_p=0x%016llx "
                      "m_a=0x%016llx data=0x%016llx key=0x%016llx",
                      v, last, static_cast<unsigned long long>(got),
                      static_cast<unsigned long long>(expected),
                      static_cast<unsigned long long>(s.data),
                      static_cast<unsigned long long>(s.key));
        expect(false, line);
      }
      expect(out_valids[static_cast<std::size_t>(last)],
             "o_valid low on the settled cycle " + std::to_string(last));
    }
  }

  // The asynchronous reset must clear both outputs on the same cycle it is
  // asserted, both at the start of the run and on the trailing pulse.
  void check_reset_pulse(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (stim[static_cast<std::size_t>(n)].rst_n) {
        continue;
      }
      const std::size_t index = static_cast<std::size_t>(n);
      if (outs[index] != 0 || out_valids[index]) {
        expect(false, "outputs not cleared by the asynchronous reset at cycle " +
                          std::to_string(n));
        return;
      }
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<bool> rst_async_n;
  sc_core::sc_signal<bool> i_valid;
  sc_core::sc_signal<std::uint64_t> i_data;
  sc_core::sc_signal<std::uint64_t> i_key;
  sc_core::sc_signal<bool> o_valid;
  sc_core::sc_signal<std::uint64_t> o_data;

  ScClock clock("clock");
  DesDecCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.clk(clk);
  dut.rst_async_n(rst_async_n);
  dut.i_valid(i_valid);
  dut.i_data(i_data);
  dut.i_key(i_key);
  dut.o_valid(o_valid);
  dut.o_data(o_data);
  driver.clk(clk);
  driver.rst_async_n(rst_async_n);
  driver.i_valid(i_valid);
  driver.i_data(i_data);
  driver.i_key(i_key);
  driver.o_valid(o_valid);
  driver.o_data(o_data);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
