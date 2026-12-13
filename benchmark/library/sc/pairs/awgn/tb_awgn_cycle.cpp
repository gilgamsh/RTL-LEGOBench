// SPDX-License-Identifier: MIT

// Testbench for the awgn companion pair.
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

#include "awgn_arch.h"
#include "awgn_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::awgn::Params;
using cbb_sc::awgn::AwgnArch;
using cbb_sc::awgn::AwgnContractView;
using cbb_sc::awgn::AwgnCycle;
using cbb_sc::awgn::Request;
using cbb_sc::awgn::Response;
using cbb_sc::awgn::AwgnContractView;

namespace {
constexpr int kNumCycles = 24;
constexpr int kNumInputs = 3;
constexpr int kInputWidths[kNumInputs] = {4, Params::kDataWidth, Params::kDataWidth};
constexpr int kNumOutputs = 1;
constexpr int kOutputWidths[kNumOutputs] = {Params::kDataWidth};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(4);
  const std::uint64_t m1 = mask_of(Params::kDataWidth);
  const std::uint64_t m2 = mask_of(Params::kDataWidth);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x100ull & m2;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1000ull & m1;
    s[2] = 0x100ull & m2;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x3ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x80ull & m2;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0xFull & m0;
    s[1] = 0x7FFFull & m1;
    s[2] = 0x7FFFull & m2;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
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
  sc_core::sc_out<std::uint64_t> noise_index{"noise_index"};
  sc_core::sc_out<std::uint64_t> signal_in{"signal_in"};
  sc_core::sc_out<std::uint64_t> noise_scale{"noise_scale"};
  sc_core::sc_in<std::uint64_t> signal_out{"signal_out"};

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
    noise_index.write(s[0]);
    signal_in.write(s[1]);
    noise_scale.write(s[2]);
  }

  void record(std::size_t index) {
    outs[index][0] = signal_out.read();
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

    std::cout << "[sc] awgn M_P: " << failures << " failure(s)\n";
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
      rq.noise_index = stim[static_cast<std::size_t>(n)][0];
      rq.signal_in = stim[static_cast<std::size_t>(n)][1];
      rq.noise_scale = stim[static_cast<std::size_t>(n)][2];
      const Response want = AwgnContractView<>::apply(rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.signal_out,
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
      rq.noise_index = static_cast<std::uint64_t>(i * 3 + 0) & mask_of(kInputWidths[0]);
      rq.signal_in = static_cast<std::uint64_t>(i * 3 + 1) & mask_of(kInputWidths[1]);
      rq.noise_scale = static_cast<std::uint64_t>(i * 3 + 2) & mask_of(kInputWidths[2]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = AwgnContractView<>::apply(rq);
      expect(got.signal_out == want.signal_out, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] awgn M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> noise_index{"noise_index"};
  sc_core::sc_signal<std::uint64_t> signal_in{"signal_in"};
  sc_core::sc_signal<std::uint64_t> noise_scale{"noise_scale"};
  sc_core::sc_signal<std::uint64_t> signal_out{"signal_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  AwgnCycle<> dut{"dut"};
  dut.noise_index(noise_index);
  dut.signal_in(signal_in);
  dut.noise_scale(noise_scale);
  dut.signal_out(signal_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.noise_index(noise_index);
  driver.signal_in(signal_in);
  driver.noise_scale(noise_scale);
  driver.signal_out(signal_out);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
AwgnArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] AWGN PAIR PASS\n"
                              : "[sc] AWGN PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
