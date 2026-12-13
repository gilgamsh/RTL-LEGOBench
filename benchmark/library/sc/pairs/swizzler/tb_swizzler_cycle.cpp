// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the swizzler companion pair.
//
// It does three things:
//   1. generates a deterministic stimulus, drives the M_P companion and writes
//      `build/stim.txt` (inputs per cycle) plus `build/sc_out.txt` (M_P outputs
//      per cycle) for the RTL co-simulation to consume;
//   2. checks M_P against the M_A contract view on the same vectors, so the two
//      companions of the pair are proven to agree;
//   3. re-checks the four hand-computed vectors that the existing
//      `library/verify/swizzler_tb.sv` encodes.
//
// Cycle convention (shared with tb_swizzler_cosim.sv): inputs are driven at a
// clk negedge, registers commit at the next posedge, and outputs are recorded
// at the following negedge. Posedges land at 5, 15, 25 ns; negedges at 10, 20,
// 30 ns.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "swizzler_arch.h"
#include "swizzler_cycle.h"

using cbb_sc::clog2;
using cbb_sc::ScClock;
using cbb_sc::swizzler::Params;
using cbb_sc::swizzler::SwizzleRequest;
using cbb_sc::swizzler::SwizzleResponse;
using cbb_sc::swizzler::SwizzlerArch;
using cbb_sc::swizzler::SwizzlerContractView;
using cbb_sc::swizzler::SwizzlerCycle;

namespace {

constexpr int kHoldCycles = 4;   // cycles each stimulus vector is held
constexpr int kResetCycles = 3;  // leading cycles with rst_n low
constexpr int kResetPulse = 2;   // trailing async-reset pulse width
constexpr int kNumVectors = 12;
constexpr int kNumCycles =
    kResetCycles + kHoldCycles * kNumVectors + kResetPulse + 2;

struct Stim {
  bool rst_n = true;
  bool bypass = false;
  std::uint64_t map = 0;
  std::uint64_t data = 0;
  std::uint64_t op = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0xC0FFEEu;

  // Leading reset.
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }

  int cycle = kResetCycles;
  for (int v = 0; v < kNumVectors; ++v) {
    Stim s;
    s.rst_n = true;
    s.bypass = (v % 5) == 3;
    s.data = (static_cast<std::uint64_t>(lcg(state)) << 32) | lcg(state);
    s.data &= cbb_sc::mask_of(Params::kDataBits);
    s.map = 0;
    for (int g = 0; g < Params::kNumLanes; ++g) {
      // Every fourth vector injects an out-of-range map entry.
      const std::uint64_t entry = ((v % 4) == 2 && g == 1)
                                      ? static_cast<std::uint64_t>(Params::kNumLanes)
                                      : (lcg(state) % Params::kNumLanes);
      s.map |= entry << (Params::kSwizzleMapWidth * g);
    }
    s.op = lcg(state) % (1u << Params::kOpModeWidth);
    for (int h = 0; h < kHoldCycles; ++h) {
      stim[static_cast<std::size_t>(cycle++)] = s;
    }
  }

  // Trailing asynchronous reset pulse, then release and drain.
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(cycle)].rst_n = false;
    stim[static_cast<std::size_t>(cycle)].map = 0;
    ++cycle;
  }
  for (; cycle < kNumCycles; ++cycle) {
    stim[static_cast<std::size_t>(cycle)].rst_n = true;
  }
  return stim;
}

}  // namespace

// Drives the M_P companion and dumps the co-simulation stimulus/expectation.
SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> bypass{"bypass"};
  sc_core::sc_out<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> map_flat{"map_flat"};
  sc_core::sc_out<std::uint64_t> op_mode{"op_mode"};
  sc_core::sc_in<std::uint64_t> data_out{"data_out"};
  sc_core::sc_in<bool> parity_error{"parity_error"};
  sc_core::sc_in<bool> invalid_error{"invalid_error"};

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
    bypass.write(s.bypass);
    map_flat.write(s.map);
    data_in.write(s.data);
    op_mode.write(s.op);
  }

  void record(std::size_t index) {
    outs[index] = data_out.read();
    parities[index] = parity_error.read();
    invalids[index] = invalid_error.read();
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), 0);
    parities.assign(static_cast<std::size_t>(kNumCycles), false);
    invalids.assign(static_cast<std::size_t>(kNumCycles), false);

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
    check_known_vectors();
    check_reset_pulse();

    std::cout << "[sc] swizzler M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " num_lanes=" << Params::kNumLanes
       << " data_width=" << Params::kDataWidth
       << " register_output=" << Params::kRegisterOutput
       << " enable_parity_check=" << Params::kEnableParityCheck
       << " op_mode_width=" << Params::kOpModeWidth
       << " swizzle_map_width=" << Params::kSwizzleMapWidth << "\n";
    for (const Stim& s : stim) {
      char line[128];
      std::snprintf(line, sizeof(line), "%d %d %0*llx %0*llx %0*llx\n",
                    s.rst_n ? 1 : 0, s.bypass ? 1 : 0,
                    (Params::kMapBits + 3) / 4,
                    static_cast<unsigned long long>(s.map),
                    (Params::kDataBits + 3) / 4,
                    static_cast<unsigned long long>(s.data),
                    (Params::kOpModeWidth + 3) / 4,
                    static_cast<unsigned long long>(s.op));
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%0*llx %d %d\n",
                    (Params::kDataBits + 3) / 4,
                    static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)]),
                    parities[static_cast<std::size_t>(n)] ? 1 : 0,
                    invalids[static_cast<std::size_t>(n)] ? 1 : 0);
      of << line;
    }
  }

  // M_A and M_P must agree on every held vector once the pipeline is full.
  void check_contract_view(const std::vector<Stim>& stim) {
    for (int v = 0; v < kNumVectors; ++v) {
      const std::size_t first = static_cast<std::size_t>(kResetCycles + v * kHoldCycles);
      const std::size_t last = first + kHoldCycles - 1;
      const Stim& s = stim[first];
      SwizzleRequest request;
      request.bypass = s.bypass;
      request.data_in = s.data;
      request.swizzle_map_flat = s.map;
      request.operation_mode = s.op;
      const SwizzleResponse expected = SwizzlerContractView<>::apply(request);

      expect(outs[last] == expected.data_out,
             "M_A/M_P data_out mismatch on vector " + std::to_string(v) + ": m_p=0x" +
                 hex(outs[last]) + " m_a=0x" + hex(expected.data_out) + " in=0x" +
                 hex(s.data) + " map=0x" + hex(s.map) + " bypass=" +
                 std::to_string(s.bypass));
      expect(invalids[last] == expected.invalid_mapping_error,
             "M_A/M_P invalid_mapping_error mismatch on vector " + std::to_string(v));
      expect(parities[last] == expected.parity_error,
             "M_A/M_P parity_error mismatch on vector " + std::to_string(v));
    }
  }

  static std::string hex(std::uint64_t value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%llx",
                  static_cast<unsigned long long>(value));
    return std::string(buffer);
  }

  // The four vectors encoded by library/verify/swizzler_tb.sv.
  void check_known_vectors() {
    struct Known {
      const char* name;
      SwizzleRequest request;
      std::uint64_t data_out;
      bool invalid;
      bool check_data;
    };
    const std::uint64_t kMapIdentity = 0x0 | (1 << 3) | (2 << 6) | (3 << 9);
    const std::uint64_t kMapReverse = 3 | (2 << 3) | (1 << 6) | (0 << 9);
    const Known known[] = {
        {"TEST 1 identity + bit reverse",
         {false, 0x04030201ull, kMapIdentity, 0}, 0x20C04080ull, false, true},
        {"TEST 2 reverse mapping",
         {false, 0xDDCCBBAAull, kMapReverse, 0}, 0x55DD33BBull, false, true},
        {"TEST 3 bypass",
         {true, 0x44332211ull, 0x0 | (0 << 3) | (1 << 6) | (2 << 9), 0},
         0x22CC4488ull, false, true},
        {"TEST 4 invalid map entry",
         {false, 0x88776655ull, 4 | (1 << 3) | (2 << 6) | (3 << 9), 0},
         0x0ull, true, false},
    };
    for (const Known& k : known) {
      const SwizzleResponse got = SwizzlerContractView<>::apply(k.request);
      if (k.check_data) {
        expect(got.data_out == k.data_out,
               std::string("M_A mismatch on ") + k.name);
      }
      expect(got.invalid_mapping_error == k.invalid,
             std::string("M_A invalid flag mismatch on ") + k.name);
    }
  }

  void check_reset_pulse() {
    const std::size_t first = static_cast<std::size_t>(
        kResetCycles + kHoldCycles * kNumVectors + kResetPulse);
    for (std::size_t n = first; n < outs.size(); ++n) {
      expect(outs[n] == 0, "M_P data_out not cleared by asynchronous reset");
      expect(!invalids[n], "M_P invalid_mapping_error not cleared by reset");
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs;
  std::vector<bool> parities;
  std::vector<bool> invalids;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<SwizzleRequest> req{"req"};
  sc_core::sc_fifo_in<SwizzleResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int i = 0; i < 4; ++i) {
      SwizzleRequest request;
      request.bypass = (i % 2) == 1;
      request.data_in = 0x01020304ull * static_cast<unsigned>(i + 1);
      request.swizzle_map_flat = 3 | (2 << 3) | (1 << 6) | (0 << 9);
      request.operation_mode = static_cast<std::uint64_t>(i);
      req.write(request);
      const SwizzleResponse got = rsp.read();
      const SwizzleResponse expected = SwizzlerContractView<>::apply(request);
      if (got.data_out != expected.data_out ||
          got.invalid_mapping_error != expected.invalid_mapping_error) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] swizzler M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> bypass{"bypass"};
  sc_core::sc_signal<std::uint64_t> data_in{"data_in"};
  sc_core::sc_signal<std::uint64_t> map_flat{"map_flat"};
  sc_core::sc_signal<std::uint64_t> op_mode{"op_mode"};
  sc_core::sc_signal<std::uint64_t> data_out{"data_out"};
  sc_core::sc_signal<bool> parity_error{"parity_error"};
  sc_core::sc_signal<bool> invalid_error{"invalid_error"};

  ScClock clock{"clock"};
  clock.clk(clk);

  SwizzlerCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst_n(rst_n);
  dut.bypass(bypass);
  dut.data_in(data_in);
  dut.swizzle_map_flat(map_flat);
  dut.operation_mode(op_mode);
  dut.data_out(data_out);
  dut.parity_error(parity_error);
  dut.invalid_mapping_error(invalid_error);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.bypass(bypass);
  driver.data_in(data_in);
  driver.map_flat(map_flat);
  driver.op_mode(op_mode);
  driver.data_out(data_out);
  driver.parity_error(parity_error);
  driver.invalid_error(invalid_error);

  sc_core::sc_fifo<SwizzleRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SwizzleResponse> arch_rsp{"arch_rsp", 4};
  SwizzlerArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] SWIZZLER PAIR PASS\n"
                              : "[sc] SWIZZLER PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
