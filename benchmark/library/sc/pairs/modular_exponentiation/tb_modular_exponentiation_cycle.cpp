// SPDX-License-Identifier: MIT

// Testbench for the modular_exponentiation companion pair.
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

#include "modular_exponentiation_arch.h"
#include "modular_exponentiation_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::modular_exponentiation::Params;
using cbb_sc::modular_exponentiation::ModularExponentiationArch;
using cbb_sc::modular_exponentiation::ModularExponentiationContractView;
using cbb_sc::modular_exponentiation::ModularExponentiationCycle;
using cbb_sc::modular_exponentiation::Request;
using cbb_sc::modular_exponentiation::Response;
using cbb_sc::modular_exponentiation::State;
using cbb_sc::modular_exponentiation::ModularExponentiationContractView;

namespace {
constexpr int kNumCycles = 220;
constexpr int kNumInputs = 5;
constexpr int kInputWidths[kNumInputs] = {1, 1, Params::kWidth, Params::kWidth, Params::kWidth};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kWidth, 1};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(1);
  const std::uint64_t m1 = mask_of(1);
  const std::uint64_t m2 = mask_of(Params::kWidth);
  const std::uint64_t m3 = mask_of(Params::kWidth);
  const std::uint64_t m4 = mask_of(Params::kWidth);
  int cycle = 0;
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x5ull & m3;
    s[4] = 0xFBull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x5ull & m3;
    s[4] = 0xFBull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x3ull & m2;
    s[3] = 0x5ull & m3;
    s[4] = 0xFBull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0xFBull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x2ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0xFBull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x5ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x0ull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 8 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x5ull & m2;
    s[3] = 0x3ull & m3;
    s[4] = 0x0ull & m4;
    for (int h = 0; h < 8 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
    s[3] = lcg(state) & m3;
    s[4] = lcg(state) & m4;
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
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<std::uint64_t> start{"start"};
  sc_core::sc_out<std::uint64_t> base{"base"};
  sc_core::sc_out<std::uint64_t> exponent{"exponent"};
  sc_core::sc_out<std::uint64_t> mod_val{"mod_val"};
  sc_core::sc_in<std::uint64_t> result{"result"};
  sc_core::sc_in<std::uint64_t> done{"done"};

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
    rst.write(s[0] != 0);
    start.write(s[1]);
    base.write(s[2]);
    exponent.write(s[3]);
    mod_val.write(s[4]);
  }

  void record(std::size_t index) {
    outs[index][0] = result.read();
    outs[index][1] = done.read();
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

    std::cout << "[sc] modular_exponentiation M_P: " << failures << " failure(s)\n";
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
    State ref;
    for (int n = 0; n < kNumCycles; ++n) {
      Request rq;
      rq.rst = stim[static_cast<std::size_t>(n)][0];
      rq.start = stim[static_cast<std::size_t>(n)][1];
      rq.base = stim[static_cast<std::size_t>(n)][2];
      rq.exponent = stim[static_cast<std::size_t>(n)][3];
      rq.mod_val = stim[static_cast<std::size_t>(n)][4];
      const Response want = ModularExponentiationContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.result && outs[static_cast<std::size_t>(n)][1] == want.done,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.result));
    }
  }

  void check_corners() {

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
    State ref;
    for (int i = 0; i < 8; ++i) {
      Request rq;
      rq.rst = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.start = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.base = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.exponent = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.mod_val = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = ModularExponentiationContractView<>::apply(ref, rq);
      expect(got.result == want.result && got.done == want.done, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] modular_exponentiation M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<std::uint64_t> start{"start"};
  sc_core::sc_signal<std::uint64_t> base{"base"};
  sc_core::sc_signal<std::uint64_t> exponent{"exponent"};
  sc_core::sc_signal<std::uint64_t> mod_val{"mod_val"};
  sc_core::sc_signal<std::uint64_t> result{"result"};
  sc_core::sc_signal<std::uint64_t> done{"done"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ModularExponentiationCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.start(start);
  dut.base(base);
  dut.exponent(exponent);
  dut.mod_val(mod_val);
  dut.result(result);
  dut.done(done);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.start(start);
  driver.base(base);
  driver.exponent(exponent);
  driver.mod_val(mod_val);
  driver.result(result);
  driver.done(done);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
ModularExponentiationArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] MODULAR_EXPONENTIATION PAIR PASS\n"
                              : "[sc] MODULAR_EXPONENTIATION PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
