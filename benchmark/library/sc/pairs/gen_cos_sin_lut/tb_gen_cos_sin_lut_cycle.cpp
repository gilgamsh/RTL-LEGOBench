// SPDX-License-Identifier: MIT

// Testbench for the gen_cos_sin_lut companion pair.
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

#include "gen_cos_sin_lut_arch.h"
#include "gen_cos_sin_lut_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::gen_cos_sin_lut::Params;
using cbb_sc::gen_cos_sin_lut::GenCosSinLutArch;
using cbb_sc::gen_cos_sin_lut::GenCosSinLutContractView;
using cbb_sc::gen_cos_sin_lut::GenCosSinLutCycle;
using cbb_sc::gen_cos_sin_lut::Request;
using cbb_sc::gen_cos_sin_lut::Response;
using cbb_sc::gen_cos_sin_lut::GenCosSinLutContractView;

namespace {
constexpr int kNumCycles = 24;
constexpr int kNumInputs = 1;
constexpr int kInputWidths[kNumInputs] = {Params::kNbwAng};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kNbwCos, Params::kNbwCos};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(Params::kNbwAng);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x10ull & m0;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x20ull & m0;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x40ull & m0;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x60ull & m0;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x7Full & m0;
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
  sc_core::sc_out<std::uint64_t> i_angle{"i_angle"};
  sc_core::sc_in<std::uint64_t> o_cos{"o_cos"};
  sc_core::sc_in<std::uint64_t> o_sin{"o_sin"};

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
    i_angle.write(s[0]);
  }

  void record(std::size_t index) {
    outs[index][0] = o_cos.read();
    outs[index][1] = o_sin.read();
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

    std::cout << "[sc] gen_cos_sin_lut M_P: " << failures << " failure(s)\n";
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
      rq.i_angle = stim[static_cast<std::size_t>(n)][0];
      const Response want = GenCosSinLutContractView<>::apply(rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.o_cos && outs[static_cast<std::size_t>(n)][1] == want.o_sin,
             "M_A/M_P mismatch on cycle " + std::to_string(n));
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
    for (int i = 0; i < 4; ++i) {
      Request rq;
      rq.i_angle = static_cast<std::uint64_t>(i * 3 + 0) & mask_of(kInputWidths[0]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = GenCosSinLutContractView<>::apply(rq);
      expect(got.o_cos == want.o_cos && got.o_sin == want.o_sin, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] gen_cos_sin_lut M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> i_angle{"i_angle"};
  sc_core::sc_signal<std::uint64_t> o_cos{"o_cos"};
  sc_core::sc_signal<std::uint64_t> o_sin{"o_sin"};

  ScClock clock{"clock"};
  clock.clk(clk);

  GenCosSinLutCycle<> dut{"dut"};
  dut.i_angle(i_angle);
  dut.o_cos(o_cos);
  dut.o_sin(o_sin);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_angle(i_angle);
  driver.o_cos(o_cos);
  driver.o_sin(o_sin);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
GenCosSinLutArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] GEN_COS_SIN_LUT PAIR PASS\n"
                              : "[sc] GEN_COS_SIN_LUT PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
