// SPDX-License-Identifier: MIT

// Testbench for the error_calc companion pair.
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

#include "error_calc_arch.h"
#include "error_calc_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::error_calc::Params;
using cbb_sc::error_calc::ErrorCalcArch;
using cbb_sc::error_calc::ErrorCalcContractView;
using cbb_sc::error_calc::ErrorCalcCycle;
using cbb_sc::error_calc::Request;
using cbb_sc::error_calc::Response;
using cbb_sc::error_calc::ErrorCalcContractView;

namespace {
constexpr int kNumCycles = 32;
constexpr int kNumInputs = 4;
constexpr int kInputWidths[kNumInputs] = {Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kDataWidth, Params::kDataWidth};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(Params::kDataWidth);
  const std::uint64_t m1 = mask_of(Params::kDataWidth);
  const std::uint64_t m2 = mask_of(Params::kDataWidth);
  const std::uint64_t m3 = mask_of(Params::kDataWidth);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x4000ull;
    s[1] = 0x0ull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x8000ull;
    s[1] = 0x7FFFull;
    s[2] = 0x0ull;
    s[3] = 0x0ull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull;
    s[1] = 0x2ull;
    s[2] = 0x3ull;
    s[3] = 0x4ull;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
    s[3] = lcg(state) & m3;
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
  sc_core::sc_out<std::uint64_t> data_real{"data_real"};
  sc_core::sc_out<std::uint64_t> data_imag{"data_imag"};
  sc_core::sc_out<std::uint64_t> desired_real{"desired_real"};
  sc_core::sc_out<std::uint64_t> desired_imag{"desired_imag"};
  sc_core::sc_in<std::uint64_t> error_real{"error_real"};
  sc_core::sc_in<std::uint64_t> error_imag{"error_imag"};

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
    data_real.write(s[0]);
    data_imag.write(s[1]);
    desired_real.write(s[2]);
    desired_imag.write(s[3]);
  }

  void record(std::size_t index) {
    outs[index][0] = error_real.read();
    outs[index][1] = error_imag.read();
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

    std::cout << "[sc] error_calc M_P: " << failures << " failure(s)\n";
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
      rq.data_real = stim[static_cast<std::size_t>(n)][0];
      rq.data_imag = stim[static_cast<std::size_t>(n)][1];
      rq.desired_real = stim[static_cast<std::size_t>(n)][2];
      rq.desired_imag = stim[static_cast<std::size_t>(n)][3];
      const Response want = ErrorCalcContractView<>::apply(rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.error_real && outs[static_cast<std::size_t>(n)][1] == want.error_imag,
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
      rq.data_real = static_cast<std::uint64_t>(i * 3 + 0) & mask_of(kInputWidths[0]);
      rq.data_imag = static_cast<std::uint64_t>(i * 3 + 1) & mask_of(kInputWidths[1]);
      rq.desired_real = static_cast<std::uint64_t>(i * 3 + 2) & mask_of(kInputWidths[2]);
      rq.desired_imag = static_cast<std::uint64_t>(i * 3 + 3) & mask_of(kInputWidths[3]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = ErrorCalcContractView<>::apply(rq);
      expect(got.error_real == want.error_real && got.error_imag == want.error_imag, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] error_calc M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> data_real{"data_real"};
  sc_core::sc_signal<std::uint64_t> data_imag{"data_imag"};
  sc_core::sc_signal<std::uint64_t> desired_real{"desired_real"};
  sc_core::sc_signal<std::uint64_t> desired_imag{"desired_imag"};
  sc_core::sc_signal<std::uint64_t> error_real{"error_real"};
  sc_core::sc_signal<std::uint64_t> error_imag{"error_imag"};

  ScClock clock{"clock"};
  clock.clk(clk);

  ErrorCalcCycle<> dut{"dut"};
  dut.data_real(data_real);
  dut.data_imag(data_imag);
  dut.desired_real(desired_real);
  dut.desired_imag(desired_imag);
  dut.error_real(error_real);
  dut.error_imag(error_imag);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.data_real(data_real);
  driver.data_imag(data_imag);
  driver.desired_real(desired_real);
  driver.desired_imag(desired_imag);
  driver.error_real(error_real);
  driver.error_imag(error_imag);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
ErrorCalcArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] ERROR_CALC PAIR PASS\n"
                              : "[sc] ERROR_CALC PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
