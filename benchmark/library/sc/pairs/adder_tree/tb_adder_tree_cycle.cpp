// SPDX-License-Identifier: MIT

// Testbench for the adder_tree companion pair.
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

#include "adder_tree_arch.h"
#include "adder_tree_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::adder_tree::Params;
using cbb_sc::adder_tree::AdderTreeArch;
using cbb_sc::adder_tree::AdderTreeContractView;
using cbb_sc::adder_tree::AdderTreeCycle;
using cbb_sc::adder_tree::Request;
using cbb_sc::adder_tree::Response;
using cbb_sc::adder_tree::State;
using cbb_sc::adder_tree::AdderTreeContractView;

namespace {
constexpr int kNumCycles = 40;
constexpr int kNumInputs = 10;
constexpr int kInputWidths[kNumInputs] = {1, 1, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth};
constexpr int kNumOutputs = 2;
constexpr int kOutputWidths[kNumOutputs] = {Params::kOutputWidth, 1};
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
  const std::uint64_t m2 = mask_of(Params::kDataWidth);
  const std::uint64_t m3 = mask_of(Params::kDataWidth);
  const std::uint64_t m4 = mask_of(Params::kDataWidth);
  const std::uint64_t m5 = mask_of(Params::kDataWidth);
  const std::uint64_t m6 = mask_of(Params::kDataWidth);
  const std::uint64_t m7 = mask_of(Params::kDataWidth);
  const std::uint64_t m8 = mask_of(Params::kDataWidth);
  const std::uint64_t m9 = mask_of(Params::kDataWidth);
  int cycle = 0;
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    s[8] = 0x0ull & m8;
    s[9] = 0x0ull & m9;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0xFFFFFFFFull & m2;
    s[3] = 0xFFFFFFFFull & m3;
    s[4] = 0xFFFFFFFFull & m4;
    s[5] = 0xFFFFFFFFull & m5;
    s[6] = 0xFFFFFFFFull & m6;
    s[7] = 0xFFFFFFFFull & m7;
    s[8] = 0xFFFFFFFFull & m8;
    s[9] = 0xFFFFFFFFull & m9;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x7FFFFFFFull & m2;
    s[3] = 0x7FFFFFFFull & m3;
    s[4] = 0x7FFFFFFFull & m4;
    s[5] = 0x7FFFFFFFull & m5;
    s[6] = 0x7FFFFFFFull & m6;
    s[7] = 0x7FFFFFFFull & m7;
    s[8] = 0x7FFFFFFFull & m8;
    s[9] = 0x7FFFFFFFull & m9;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x1ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x1ull & m7;
    s[8] = 0x1ull & m8;
    s[9] = 0x1ull & m9;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x80000000ull & m2;
    s[3] = 0x80000000ull & m3;
    s[4] = 0x80000000ull & m4;
    s[5] = 0x80000000ull & m5;
    s[6] = 0x80000000ull & m6;
    s[7] = 0x80000000ull & m7;
    s[8] = 0x80000000ull & m8;
    s[9] = 0x80000000ull & m9;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  for (; cycle < kNumCycles; ++cycle) {
    Stim s{};
    s[0] = lcg(state) & m0;
    s[1] = lcg(state) & m1;
    s[2] = lcg(state) & m2;
    s[3] = lcg(state) & m3;
    s[4] = lcg(state) & m4;
    s[5] = lcg(state) & m5;
    s[6] = lcg(state) & m6;
    s[7] = lcg(state) & m7;
    s[8] = lcg(state) & m8;
    s[9] = lcg(state) & m9;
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
  sc_core::sc_out<bool> arst_n{"arst_n"};
  sc_core::sc_out<std::uint64_t> valid_in{"valid_in"};
  sc_core::sc_out<std::uint64_t> data_in_0{"data_in_0"};
  sc_core::sc_out<std::uint64_t> data_in_1{"data_in_1"};
  sc_core::sc_out<std::uint64_t> data_in_2{"data_in_2"};
  sc_core::sc_out<std::uint64_t> data_in_3{"data_in_3"};
  sc_core::sc_out<std::uint64_t> data_in_4{"data_in_4"};
  sc_core::sc_out<std::uint64_t> data_in_5{"data_in_5"};
  sc_core::sc_out<std::uint64_t> data_in_6{"data_in_6"};
  sc_core::sc_out<std::uint64_t> data_in_7{"data_in_7"};
  sc_core::sc_in<std::uint64_t> sum_out{"sum_out"};
  sc_core::sc_in<std::uint64_t> valid_out{"valid_out"};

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
    arst_n.write(s[0] != 0);
    valid_in.write(s[1]);
    data_in_0.write(s[2]);
    data_in_1.write(s[3]);
    data_in_2.write(s[4]);
    data_in_3.write(s[5]);
    data_in_4.write(s[6]);
    data_in_5.write(s[7]);
    data_in_6.write(s[8]);
    data_in_7.write(s[9]);
  }

  void record(std::size_t index) {
    outs[index][0] = sum_out.read();
    outs[index][1] = valid_out.read();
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

    std::cout << "[sc] adder_tree M_P: " << failures << " failure(s)\n";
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
      rq.arst_n = stim[static_cast<std::size_t>(n)][0];
      rq.valid_in = stim[static_cast<std::size_t>(n)][1];
      rq.data_in_0 = stim[static_cast<std::size_t>(n)][2];
      rq.data_in_1 = stim[static_cast<std::size_t>(n)][3];
      rq.data_in_2 = stim[static_cast<std::size_t>(n)][4];
      rq.data_in_3 = stim[static_cast<std::size_t>(n)][5];
      rq.data_in_4 = stim[static_cast<std::size_t>(n)][6];
      rq.data_in_5 = stim[static_cast<std::size_t>(n)][7];
      rq.data_in_6 = stim[static_cast<std::size_t>(n)][8];
      rq.data_in_7 = stim[static_cast<std::size_t>(n)][9];
      const Response want = AdderTreeContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.sum_out && outs[static_cast<std::size_t>(n)][1] == want.valid_out,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.sum_out));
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
      rq.arst_n = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.valid_in = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.data_in_0 = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.data_in_1 = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.data_in_2 = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.data_in_3 = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.data_in_4 = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.data_in_5 = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.data_in_6 = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.data_in_7 = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = AdderTreeContractView<>::apply(ref, rq);
      expect(got.sum_out == want.sum_out && got.valid_out == want.valid_out, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] adder_tree M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> arst_n{"arst_n"};
  sc_core::sc_signal<std::uint64_t> valid_in{"valid_in"};
  sc_core::sc_signal<std::uint64_t> data_in_0{"data_in_0"};
  sc_core::sc_signal<std::uint64_t> data_in_1{"data_in_1"};
  sc_core::sc_signal<std::uint64_t> data_in_2{"data_in_2"};
  sc_core::sc_signal<std::uint64_t> data_in_3{"data_in_3"};
  sc_core::sc_signal<std::uint64_t> data_in_4{"data_in_4"};
  sc_core::sc_signal<std::uint64_t> data_in_5{"data_in_5"};
  sc_core::sc_signal<std::uint64_t> data_in_6{"data_in_6"};
  sc_core::sc_signal<std::uint64_t> data_in_7{"data_in_7"};
  sc_core::sc_signal<std::uint64_t> sum_out{"sum_out"};
  sc_core::sc_signal<std::uint64_t> valid_out{"valid_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  AdderTreeCycle<> dut{"dut"};
  dut.clk(clk);
  dut.arst_n(arst_n);
  dut.valid_in(valid_in);
  dut.data_in_0(data_in_0);
  dut.data_in_1(data_in_1);
  dut.data_in_2(data_in_2);
  dut.data_in_3(data_in_3);
  dut.data_in_4(data_in_4);
  dut.data_in_5(data_in_5);
  dut.data_in_6(data_in_6);
  dut.data_in_7(data_in_7);
  dut.sum_out(sum_out);
  dut.valid_out(valid_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.arst_n(arst_n);
  driver.valid_in(valid_in);
  driver.data_in_0(data_in_0);
  driver.data_in_1(data_in_1);
  driver.data_in_2(data_in_2);
  driver.data_in_3(data_in_3);
  driver.data_in_4(data_in_4);
  driver.data_in_5(data_in_5);
  driver.data_in_6(data_in_6);
  driver.data_in_7(data_in_7);
  driver.sum_out(sum_out);
  driver.valid_out(valid_out);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
AdderTreeArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] ADDER_TREE PAIR PASS\n"
                              : "[sc] ADDER_TREE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
