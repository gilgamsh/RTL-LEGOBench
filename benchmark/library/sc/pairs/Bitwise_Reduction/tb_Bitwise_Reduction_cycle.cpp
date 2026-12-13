// SPDX-License-Identifier: MIT

// Testbench for the Bitwise_Reduction companion pair.
//
// Drives M_P, dumps build/stim.txt + build/sc_out.txt for the RTL co-simulation,
// and checks M_P against the M_A contract view on the same vectors.
//
// Cycle convention: inputs are driven at a clk negedge; registers commit at the
// next posedge; outputs are recorded at the following negedge.  Therefore the
// recorded stream satisfies out[n] = f(in[n]) on both sides, and the co-simulation
// harness samples after the posedge of the same line iteration.

#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "Bitwise_Reduction_arch.h"
#include "Bitwise_Reduction_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::Bitwise_Reduction::Params;
using cbb_sc::Bitwise_Reduction::BitwiseReductionArch;
using cbb_sc::Bitwise_Reduction::BitwiseReductionContractView;
using cbb_sc::Bitwise_Reduction::BitwiseReductionCycle;
using cbb_sc::Bitwise_Reduction::Request;
using cbb_sc::Bitwise_Reduction::Response;

namespace {
constexpr int kNumCycles = 24;
constexpr int kNumInputs = 1;
constexpr int kInputWidths[kNumInputs] = {Params::kBitCount};
constexpr int kNumOutputs = 1;
constexpr int kOutputWidths[kNumOutputs] = {1};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(Params::kBitCount);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0xFull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x5ull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0xAull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    stim[static_cast<std::size_t>(cycle)] = s;
  }
  return stim;
}

std::string hex(std::uint64_t value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%llx", static_cast<unsigned long long>(value));
  return std::string(buffer);
}
}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<std::uint64_t> input_bits{"input_bits"};
  sc_core::sc_in<std::uint64_t> reduced_bit{"reduced_bit"};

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
    input_bits.write(s[0]);
  }

  void record(std::size_t index) {
    outs[index][0] = reduced_bit.read();
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), Outs{});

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
    check_corners();

    std::cout << "[sc] Bitwise_Reduction M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << "\n";
    for (const Stim& s : stim) {
      char line[512];
      int used = 0;
      for (int i = 0; i < kNumInputs; ++i) {
        used += std::snprintf(line + used, sizeof(line) - static_cast<std::size_t>(used),
                                "%0*llx%s", (kInputWidths[i] + 3) / 4,
                                static_cast<unsigned long long>(s[static_cast<std::size_t>(i)]),
                                i + 1 == kNumInputs ? "\n" : " ");
      }
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[512];
      int used = 0;
      for (int i = 0; i < kNumOutputs; ++i) {
        used += std::snprintf(line + used, sizeof(line) - static_cast<std::size_t>(used),
                                "%0*llx%s", (kOutputWidths[i] + 3) / 4,
                                static_cast<unsigned long long>(outs[static_cast<std::size_t>(n)][static_cast<std::size_t>(i)]),
                                i + 1 == kNumOutputs ? "\n" : " ");
      }
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      Request rq;
      rq.input_bits = stim[static_cast<std::size_t>(n)][0];
      const std::uint64_t want = BitwiseReductionContractView<>::apply(rq).reduced_bit;
      expect(outs[static_cast<std::size_t>(n)][0] == want,
             "M_A/M_P reduced_bit mismatch on cycle " + std::to_string(n) + " m_p=" +
                 hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want));
    }
  }

  void check_corners() {
    Request rq;
    rq.input_bits = 0xF;
    expect(BitwiseReductionContractView<>::apply(rq).reduced_bit == 1, "M_A AND(0xF)");
    rq.input_bits = 0x5;
    expect(BitwiseReductionContractView<>::apply(rq).reduced_bit == 0, "M_A AND(0x5)");
    rq.input_bits = 0x0;
    expect(BitwiseReductionContractView<>::apply(rq).reduced_bit == 0, "M_A AND(0x0)");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Outs> outs;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<Request> req{"req"};
  sc_core::sc_fifo_in<Response> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int i = 0; i < 4; ++i) {
      Request rq;
      rq.input_bits = 0x5u + static_cast<std::uint64_t>(i);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = BitwiseReductionContractView<>::apply(rq);
      expect(got.reduced_bit == want.reduced_bit,
             "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] Bitwise_Reduction M_A: " << failures << " failure(s)\n";
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<std::uint64_t> input_bits{"input_bits"};
  sc_core::sc_signal<std::uint64_t> reduced_bit{"reduced_bit"};

  ScClock clock{"clock"};
  clock.clk(clk);

  BitwiseReductionCycle<> dut{"dut"};
  dut.input_bits(input_bits);
  dut.reduced_bit(reduced_bit);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.input_bits(input_bits);
  driver.reduced_bit(reduced_bit);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
BitwiseReductionArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] BITWISE_REDUCTION PAIR PASS\n"
                              : "[sc] BITWISE_REDUCTION PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
