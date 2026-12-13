// SPDX-License-Identifier: MIT

// Testbench for the noobs_cpu_reg_file companion pair.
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

#include "noobs_cpu_reg_file_arch.h"
#include "noobs_cpu_reg_file_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::noobs_cpu_reg_file::Params;
using cbb_sc::noobs_cpu_reg_file::RegFileArch;
using cbb_sc::noobs_cpu_reg_file::RegFileContractView;
using cbb_sc::noobs_cpu_reg_file::RegFileCycle;
using cbb_sc::noobs_cpu_reg_file::Request;
using cbb_sc::noobs_cpu_reg_file::Response;
using cbb_sc::noobs_cpu_reg_file::State;
using cbb_sc::noobs_cpu_reg_file::RegFileContractView;

namespace {
constexpr int kNumCycles = 64;
constexpr int kNumInputs = 8;
constexpr int kInputWidths[kNumInputs] = {1, 2, 1, 2, 1, 2, 1, Params::kRegWidth};
constexpr int kNumOutputs = 6;
constexpr int kOutputWidths[kNumOutputs] = {Params::kRegWidth, Params::kRegWidth, Params::kRegWidth, Params::kRegWidth, Params::kRegWidth, Params::kRegWidth};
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
  const std::uint64_t m1 = mask_of(2);
  const std::uint64_t m2 = mask_of(1);
  const std::uint64_t m3 = mask_of(2);
  const std::uint64_t m4 = mask_of(1);
  const std::uint64_t m5 = mask_of(2);
  const std::uint64_t m6 = mask_of(1);
  const std::uint64_t m7 = mask_of(Params::kRegWidth);
  int cycle = 0;
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x0ull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0x5Aull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x2ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x1ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x3Cull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x3ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0xA5ull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x2ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x0ull & m4;
    s[5] = 0x2ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x11ull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x0ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x0ull & m5;
    s[6] = 0x0ull & m6;
    s[7] = 0xFFull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 1 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1ull & m1;
    s[2] = 0x1ull & m2;
    s[3] = 0x1ull & m3;
    s[4] = 0x1ull & m4;
    s[5] = 0x1ull & m5;
    s[6] = 0x1ull & m6;
    s[7] = 0x0ull & m7;
    for (int h = 0; h < 1 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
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
  sc_core::sc_out<bool> reset_{"reset_"};
  sc_core::sc_out<std::uint64_t> rd_sel_0{"rd_sel_0"};
  sc_core::sc_out<std::uint64_t> rd_en_0{"rd_en_0"};
  sc_core::sc_out<std::uint64_t> rd_sel_1{"rd_sel_1"};
  sc_core::sc_out<std::uint64_t> rd_en_1{"rd_en_1"};
  sc_core::sc_out<std::uint64_t> wr_sel{"wr_sel"};
  sc_core::sc_out<std::uint64_t> wr_en{"wr_en"};
  sc_core::sc_out<std::uint64_t> wr_data{"wr_data"};
  sc_core::sc_in<std::uint64_t> reg0{"reg0"};
  sc_core::sc_in<std::uint64_t> reg1{"reg1"};
  sc_core::sc_in<std::uint64_t> reg2{"reg2"};
  sc_core::sc_in<std::uint64_t> reg3{"reg3"};
  sc_core::sc_in<std::uint64_t> rd_data_0{"rd_data_0"};
  sc_core::sc_in<std::uint64_t> rd_data_1{"rd_data_1"};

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
    reset_.write(s[0] != 0);
    rd_sel_0.write(s[1]);
    rd_en_0.write(s[2]);
    rd_sel_1.write(s[3]);
    rd_en_1.write(s[4]);
    wr_sel.write(s[5]);
    wr_en.write(s[6]);
    wr_data.write(s[7]);
  }

  void record(std::size_t index) {
    outs[index][0] = reg0.read();
    outs[index][1] = reg1.read();
    outs[index][2] = reg2.read();
    outs[index][3] = reg3.read();
    outs[index][4] = rd_data_0.read();
    outs[index][5] = rd_data_1.read();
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

    std::cout << "[sc] noobs_cpu_reg_file M_P: " << failures << " failure(s)\n";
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
      rq.reset_ = stim[static_cast<std::size_t>(n)][0];
      rq.rd_sel_0 = stim[static_cast<std::size_t>(n)][1];
      rq.rd_en_0 = stim[static_cast<std::size_t>(n)][2];
      rq.rd_sel_1 = stim[static_cast<std::size_t>(n)][3];
      rq.rd_en_1 = stim[static_cast<std::size_t>(n)][4];
      rq.wr_sel = stim[static_cast<std::size_t>(n)][5];
      rq.wr_en = stim[static_cast<std::size_t>(n)][6];
      rq.wr_data = stim[static_cast<std::size_t>(n)][7];
      const Response want = RegFileContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.reg0 && outs[static_cast<std::size_t>(n)][1] == want.reg1 && outs[static_cast<std::size_t>(n)][2] == want.reg2 && outs[static_cast<std::size_t>(n)][3] == want.reg3 && outs[static_cast<std::size_t>(n)][4] == want.rd_data_0 && outs[static_cast<std::size_t>(n)][5] == want.rd_data_1,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.reg0));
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
      rq.reset_ = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.rd_sel_0 = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.rd_en_0 = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.rd_sel_1 = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.rd_en_1 = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.wr_sel = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.wr_en = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.wr_data = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = RegFileContractView<>::apply(ref, rq);
      expect(got.reg0 == want.reg0 && got.reg1 == want.reg1 && got.reg2 == want.reg2 && got.reg3 == want.reg3 && got.rd_data_0 == want.rd_data_0 && got.rd_data_1 == want.rd_data_1, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] noobs_cpu_reg_file M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> reset_{"reset_"};
  sc_core::sc_signal<std::uint64_t> rd_sel_0{"rd_sel_0"};
  sc_core::sc_signal<std::uint64_t> rd_en_0{"rd_en_0"};
  sc_core::sc_signal<std::uint64_t> rd_sel_1{"rd_sel_1"};
  sc_core::sc_signal<std::uint64_t> rd_en_1{"rd_en_1"};
  sc_core::sc_signal<std::uint64_t> wr_sel{"wr_sel"};
  sc_core::sc_signal<std::uint64_t> wr_en{"wr_en"};
  sc_core::sc_signal<std::uint64_t> wr_data{"wr_data"};
  sc_core::sc_signal<std::uint64_t> reg0{"reg0"};
  sc_core::sc_signal<std::uint64_t> reg1{"reg1"};
  sc_core::sc_signal<std::uint64_t> reg2{"reg2"};
  sc_core::sc_signal<std::uint64_t> reg3{"reg3"};
  sc_core::sc_signal<std::uint64_t> rd_data_0{"rd_data_0"};
  sc_core::sc_signal<std::uint64_t> rd_data_1{"rd_data_1"};

  ScClock clock{"clock"};
  clock.clk(clk);

  RegFileCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset_(reset_);
  dut.rd_sel_0(rd_sel_0);
  dut.rd_en_0(rd_en_0);
  dut.rd_sel_1(rd_sel_1);
  dut.rd_en_1(rd_en_1);
  dut.wr_sel(wr_sel);
  dut.wr_en(wr_en);
  dut.wr_data(wr_data);
  dut.reg0(reg0);
  dut.reg1(reg1);
  dut.reg2(reg2);
  dut.reg3(reg3);
  dut.rd_data_0(rd_data_0);
  dut.rd_data_1(rd_data_1);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset_(reset_);
  driver.rd_sel_0(rd_sel_0);
  driver.rd_en_0(rd_en_0);
  driver.rd_sel_1(rd_sel_1);
  driver.rd_en_1(rd_en_1);
  driver.wr_sel(wr_sel);
  driver.wr_en(wr_en);
  driver.wr_data(wr_data);
  driver.reg0(reg0);
  driver.reg1(reg1);
  driver.reg2(reg2);
  driver.reg3(reg3);
  driver.rd_data_0(rd_data_0);
  driver.rd_data_1(rd_data_1);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
RegFileArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] NOOBS_CPU_REG_FILE PAIR PASS\n"
                              : "[sc] NOOBS_CPU_REG_FILE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
