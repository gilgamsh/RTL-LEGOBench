// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the shift_register companion pair.
//   1. drives M_P and dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks the hand-derived delay-line property: tap j holds the sample
//      loaded j *load* pulses ago, and data_out_val is high exactly on a load.
#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "shift_register_arch.h"
#include "shift_register_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::shift_register::Params;
using cbb_sc::shift_register::ShiftRegisterArch;
using cbb_sc::shift_register::ShiftRegisterContractView;
using cbb_sc::shift_register::ShiftRegisterCycle;
using cbb_sc::shift_register::ShiftRequest;
using cbb_sc::shift_register::ShiftResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kRunCycles = 60;
constexpr int kResetPulse = 2;
constexpr int kDrain = 3;
constexpr int kNumCycles = kResetCycles + kRunCycles + kResetPulse + kDrain;

struct Stim {
  bool arst_n = true;
  bool load = false;
  std::uint64_t sample = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x5417u;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].arst_n = false;
  }
  for (int n = kResetCycles; n < kResetCycles + kRunCycles; ++n) {
    Stim s;
    s.arst_n = true;
    // A deterministic sweep of samples followed by sparse random loads, so the
    // chain is drained often enough to expose a collapsed pipeline.
    s.load = (n - kResetCycles) < 12 || ((lcg(state) >> 6) & 1u) != 0;
    s.sample = ((n - kResetCycles) < 12)
                   ? static_cast<std::uint64_t>(n - kResetCycles)
                   : (lcg(state) & Params::kDataMask);
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + i)].arst_n = false;
  }
  for (int i = 0; i < kDrain; ++i) {
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + kResetPulse + i)].load = true;
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + kResetPulse + i)].sample = 0xE0u + i;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> arst_n{"arst_n"};
  sc_core::sc_out<bool> load{"load"};
  sc_core::sc_out<std::uint64_t> new_sample{"new_sample"};
  sc_core::sc_in<std::uint64_t> data_out_packed{"data_out_packed"};
  sc_core::sc_in<bool> data_out_val{"data_out_val"};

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
    vals.assign(static_cast<std::size_t>(kNumCycles), false);
    arst_n.write(stim[0].arst_n);
    load.write(stim[0].load);
    new_sample.write(stim[0].sample);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        record(static_cast<std::size_t>(n - 1));
      }
      arst_n.write(stim[static_cast<std::size_t>(n)].arst_n);
      load.write(stim[static_cast<std::size_t>(n)].load);
      new_sample.write(stim[static_cast<std::size_t>(n)].sample);
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump(stim);
    check_contract_view(stim);
    check_delay_line(stim);

    std::cout << "[sc] shift_register M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    outs[index] = data_out_packed.read();
    vals[index] = data_out_val.read();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " taps=" << Params::kTaps
       << " data_width=" << Params::kDataWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %02llx\n", s.arst_n ? 1 : 0,
                    s.load ? 1 : 0, static_cast<unsigned long long>(s.sample));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%0*llx %d\n",
                    (Params::kPackedBits + 3) / 4,
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]),
                    vals[static_cast<std::size_t>(n)] ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    ShiftRegisterContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (!s.arst_n) {
        view = ShiftRegisterContractView<>();
      }
      ShiftRequest request;
      request.load = s.load;
      request.new_sample = s.sample;
      const ShiftResponse expected = view.apply(request);
      expect(outs[static_cast<std::size_t>(n)] == expected.data_out_packed,
             "M_A/M_P data_out mismatch at cycle " + std::to_string(n));
      expect(vals[static_cast<std::size_t>(n)] == expected.data_out_val,
             "M_A/M_P data_out_val mismatch at cycle " + std::to_string(n));
    }
  }

  // Independent property: tap j equals the sample loaded j load-pulses ago.
  void check_delay_line(const std::vector<Stim>& stim) {
    std::array<std::uint64_t, Params::kTaps> expect_taps{};
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (!s.arst_n) {
        expect_taps.fill(0);
      } else if (s.load) {
        for (int i = Params::kTaps - 1; i > 0; --i) {
          expect_taps[static_cast<std::size_t>(i)] =
              expect_taps[static_cast<std::size_t>(i - 1)];
        }
        expect_taps[0] = s.sample & Params::kDataMask;
      }
      std::uint64_t packed = 0;
      for (int j = 0; j < Params::kTaps; ++j) {
        packed |= expect_taps[static_cast<std::size_t>(j)] << (Params::kDataWidth * j);
      }
      expect(outs[static_cast<std::size_t>(n)] == packed,
             "delay-line property violated at cycle " + std::to_string(n));
      expect(vals[static_cast<std::size_t>(n)] == (s.arst_n && s.load),
             "data_out_val wrong at cycle " + std::to_string(n));
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs;
  std::vector<bool> vals;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<ShiftRequest> req{"req"};
  sc_core::sc_fifo_in<ShiftResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    ShiftRegisterContractView<> view;
    for (int i = 0; i < 12; ++i) {
      ShiftRequest request;
      request.load = (i % 3) != 0;
      request.new_sample = static_cast<std::uint64_t>(0x40 + i);
      req.write(request);
      const ShiftResponse got = rsp.read();
      const ShiftResponse expected = view.apply(request);
      if (got.data_out_packed != expected.data_out_packed ||
          got.data_out_val != expected.data_out_val) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] shift_register M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> arst_n{"arst_n"};
  sc_core::sc_signal<bool> load{"load"};
  sc_core::sc_signal<std::uint64_t> new_sample{"new_sample"};
  sc_core::sc_signal<std::uint64_t> packed{"packed"};
  sc_core::sc_signal<bool> val{"val"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ShiftRegisterCycle<> dut{"dut"};
  dut.clk(clk);
  dut.arst_n(arst_n);
  dut.load(load);
  dut.new_sample(new_sample);
  dut.data_out_packed(packed);
  dut.data_out_val(val);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.arst_n(arst_n);
  driver.load(load);
  driver.new_sample(new_sample);
  driver.data_out_packed(packed);
  driver.data_out_val(val);

  sc_core::sc_fifo<ShiftRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<ShiftResponse> arch_rsp{"arch_rsp", 4};
  ShiftRegisterArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] SHIFT_REGISTER PAIR PASS\n"
                              : "[sc] SHIFT_REGISTER PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
