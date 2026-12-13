// SPDX-License-Identifier: MIT

// Testbench for the correlate companion pair.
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

#include "correlate_arch.h"
#include "correlate_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::correlate::Params;
using cbb_sc::correlate::CorrelateArch;
using cbb_sc::correlate::CorrelateContractView;
using cbb_sc::correlate::CorrelateCycle;
using cbb_sc::correlate::Request;
using cbb_sc::correlate::Response;
using cbb_sc::correlate::CorrelateContractView;

namespace {
constexpr int kNumCycles = 24;
constexpr int kNumInputs = 4;
constexpr int kInputWidths[kNumInputs] = {Params::kTotalBits, Params::kTotalBits, Params::kNsDataIn, Params::kNsDataIn};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kNsDataIn * Params::kNbwAdderTreeIn, Params::kNsDataIn * Params::kNbwAdderTreeIn};
using Stim = std::array<std::uint64_t, kNumInputs>;
using Outs = std::array<std::uint64_t, kNumOutputs>;

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x1234u;
  const std::uint64_t m0 = mask_of(Params::kTotalBits);
  const std::uint64_t m1 = mask_of(Params::kTotalBits);
  const std::uint64_t m2 = mask_of(Params::kNsDataIn);
  const std::uint64_t m3 = mask_of(Params::kNsDataIn);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0xFFFFFFFFFFull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1Full & m2;
    s[3] = 0x0ull & m3;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x123456789Aull & m0;
    s[1] = 0x123456789Aull & m1;
    s[2] = 0x15ull & m2;
    s[3] = 0xAull & m3;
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
  sc_core::sc_out<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_out<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_out<std::uint64_t> i_conj_seq_i{"i_conj_seq_i"};
  sc_core::sc_out<std::uint64_t> i_conj_seq_q{"i_conj_seq_q"};
  sc_core::sc_in<std::uint64_t> o_sum_i{"o_sum_i"};
  sc_core::sc_in<std::uint64_t> o_sum_q{"o_sum_q"};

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
    i_data_i.write(s[0]);
    i_data_q.write(s[1]);
    i_conj_seq_i.write(s[2]);
    i_conj_seq_q.write(s[3]);
  }

  void record(std::size_t index) {
    outs[index][0] = o_sum_i.read();
    outs[index][1] = o_sum_q.read();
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

    std::cout << "[sc] correlate M_P: " << failures << " failure(s)\n";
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
      rq.i_data_i = stim[static_cast<std::size_t>(n)][0];
      rq.i_data_q = stim[static_cast<std::size_t>(n)][1];
      rq.i_conj_seq_i = stim[static_cast<std::size_t>(n)][2];
      rq.i_conj_seq_q = stim[static_cast<std::size_t>(n)][3];
      const Response want = CorrelateContractView<>::apply(rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.o_sum_i && outs[static_cast<std::size_t>(n)][1] == want.o_sum_q,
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
      rq.i_data_i = static_cast<std::uint64_t>(i * 3 + 0) & mask_of(kInputWidths[0]);
      rq.i_data_q = static_cast<std::uint64_t>(i * 3 + 1) & mask_of(kInputWidths[1]);
      rq.i_conj_seq_i = static_cast<std::uint64_t>(i * 3 + 2) & mask_of(kInputWidths[2]);
      rq.i_conj_seq_q = static_cast<std::uint64_t>(i * 3 + 3) & mask_of(kInputWidths[3]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = CorrelateContractView<>::apply(rq);
      expect(got.o_sum_i == want.o_sum_i && got.o_sum_q == want.o_sum_q, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] correlate M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_signal<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_signal<std::uint64_t> i_conj_seq_i{"i_conj_seq_i"};
  sc_core::sc_signal<std::uint64_t> i_conj_seq_q{"i_conj_seq_q"};
  sc_core::sc_signal<std::uint64_t> o_sum_i{"o_sum_i"};
  sc_core::sc_signal<std::uint64_t> o_sum_q{"o_sum_q"};

  ScClock clock{"clock"};
  clock.clk(clk);

  CorrelateCycle<> dut{"dut"};
  dut.i_data_i(i_data_i);
  dut.i_data_q(i_data_q);
  dut.i_conj_seq_i(i_conj_seq_i);
  dut.i_conj_seq_q(i_conj_seq_q);
  dut.o_sum_i(o_sum_i);
  dut.o_sum_q(o_sum_q);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_data_i(i_data_i);
  driver.i_data_q(i_data_q);
  driver.i_conj_seq_i(i_conj_seq_i);
  driver.i_conj_seq_q(i_conj_seq_q);
  driver.o_sum_i(o_sum_i);
  driver.o_sum_q(o_sum_q);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
CorrelateArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] CORRELATE PAIR PASS\n"
                              : "[sc] CORRELATE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
