// SPDX-License-Identifier: MIT

// Testbench for the coeff_update companion pair.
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

#include "coeff_update_arch.h"
#include "coeff_update_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::coeff_update::Params;
using cbb_sc::coeff_update::CoeffUpdateArch;
using cbb_sc::coeff_update::CoeffUpdateContractView;
using cbb_sc::coeff_update::CoeffUpdateCycle;
using cbb_sc::coeff_update::Request;
using cbb_sc::coeff_update::Response;
using cbb_sc::coeff_update::State;
using cbb_sc::coeff_update::CoeffUpdateContractView;

namespace {
constexpr int kNumCycles = 48;
constexpr int kNumInputs = 17;
constexpr int kInputWidths[kNumInputs] = {1, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth, Params::kDataWidth};
constexpr int kNumOutputs = 14;
constexpr int kOutputWidths[kNumOutputs] = {Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth, Params::kCoeffWidth};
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
  const std::uint64_t m1 = mask_of(Params::kDataWidth);
  const std::uint64_t m2 = mask_of(Params::kDataWidth);
  const std::uint64_t m3 = mask_of(Params::kDataWidth);
  const std::uint64_t m4 = mask_of(Params::kDataWidth);
  const std::uint64_t m5 = mask_of(Params::kDataWidth);
  const std::uint64_t m6 = mask_of(Params::kDataWidth);
  const std::uint64_t m7 = mask_of(Params::kDataWidth);
  const std::uint64_t m8 = mask_of(Params::kDataWidth);
  const std::uint64_t m9 = mask_of(Params::kDataWidth);
  const std::uint64_t m10 = mask_of(Params::kDataWidth);
  const std::uint64_t m11 = mask_of(Params::kDataWidth);
  const std::uint64_t m12 = mask_of(Params::kDataWidth);
  const std::uint64_t m13 = mask_of(Params::kDataWidth);
  const std::uint64_t m14 = mask_of(Params::kDataWidth);
  const std::uint64_t m15 = mask_of(Params::kDataWidth);
  const std::uint64_t m16 = mask_of(Params::kDataWidth);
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
    s[10] = 0x0ull & m10;
    s[11] = 0x0ull & m11;
    s[12] = 0x0ull & m12;
    s[13] = 0x0ull & m13;
    s[14] = 0x0ull & m14;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    s[3] = 0x1000ull & m3;
    s[4] = 0x1000ull & m4;
    s[5] = 0x1000ull & m5;
    s[6] = 0x1000ull & m6;
    s[7] = 0x1000ull & m7;
    s[8] = 0x1000ull & m8;
    s[9] = 0x1000ull & m9;
    s[10] = 0x800ull & m10;
    s[11] = 0x800ull & m11;
    s[12] = 0x800ull & m12;
    s[13] = 0x800ull & m13;
    s[14] = 0x800ull & m14;
    s[15] = 0x800ull & m15;
    s[16] = 0x800ull & m16;
    for (int h = 0; h < 2 && cycle < kNumCycles; ++h) stim[static_cast<std::size_t>(cycle++)] = s;
  }
  if (cycle + 2 <= kNumCycles) {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x4000ull & m1;
    s[2] = 0x4000ull & m2;
    s[3] = 0x2000ull & m3;
    s[4] = 0x2000ull & m4;
    s[5] = 0x2000ull & m5;
    s[6] = 0x2000ull & m6;
    s[7] = 0x2000ull & m7;
    s[8] = 0x2000ull & m8;
    s[9] = 0x2000ull & m9;
    s[10] = 0x1000ull & m10;
    s[11] = 0x1000ull & m11;
    s[12] = 0x1000ull & m12;
    s[13] = 0x1000ull & m13;
    s[14] = 0x1000ull & m14;
    s[15] = 0x1000ull & m15;
    s[16] = 0x1000ull & m16;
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
    s[10] = lcg(state) & m10;
    s[11] = lcg(state) & m11;
    s[12] = lcg(state) & m12;
    s[13] = lcg(state) & m13;
    s[14] = lcg(state) & m14;
    s[15] = lcg(state) & m15;
    s[16] = lcg(state) & m16;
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
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<std::uint64_t> error_real{"error_real"};
  sc_core::sc_out<std::uint64_t> error_imag{"error_imag"};
  sc_core::sc_out<std::uint64_t> data_real_0{"data_real_0"};
  sc_core::sc_out<std::uint64_t> data_real_1{"data_real_1"};
  sc_core::sc_out<std::uint64_t> data_real_2{"data_real_2"};
  sc_core::sc_out<std::uint64_t> data_real_3{"data_real_3"};
  sc_core::sc_out<std::uint64_t> data_real_4{"data_real_4"};
  sc_core::sc_out<std::uint64_t> data_real_5{"data_real_5"};
  sc_core::sc_out<std::uint64_t> data_real_6{"data_real_6"};
  sc_core::sc_out<std::uint64_t> data_imag_0{"data_imag_0"};
  sc_core::sc_out<std::uint64_t> data_imag_1{"data_imag_1"};
  sc_core::sc_out<std::uint64_t> data_imag_2{"data_imag_2"};
  sc_core::sc_out<std::uint64_t> data_imag_3{"data_imag_3"};
  sc_core::sc_out<std::uint64_t> data_imag_4{"data_imag_4"};
  sc_core::sc_out<std::uint64_t> data_imag_5{"data_imag_5"};
  sc_core::sc_out<std::uint64_t> data_imag_6{"data_imag_6"};
  sc_core::sc_in<std::uint64_t> coeff_real_0{"coeff_real_0"};
  sc_core::sc_in<std::uint64_t> coeff_real_1{"coeff_real_1"};
  sc_core::sc_in<std::uint64_t> coeff_real_2{"coeff_real_2"};
  sc_core::sc_in<std::uint64_t> coeff_real_3{"coeff_real_3"};
  sc_core::sc_in<std::uint64_t> coeff_real_4{"coeff_real_4"};
  sc_core::sc_in<std::uint64_t> coeff_real_5{"coeff_real_5"};
  sc_core::sc_in<std::uint64_t> coeff_real_6{"coeff_real_6"};
  sc_core::sc_in<std::uint64_t> coeff_imag_0{"coeff_imag_0"};
  sc_core::sc_in<std::uint64_t> coeff_imag_1{"coeff_imag_1"};
  sc_core::sc_in<std::uint64_t> coeff_imag_2{"coeff_imag_2"};
  sc_core::sc_in<std::uint64_t> coeff_imag_3{"coeff_imag_3"};
  sc_core::sc_in<std::uint64_t> coeff_imag_4{"coeff_imag_4"};
  sc_core::sc_in<std::uint64_t> coeff_imag_5{"coeff_imag_5"};
  sc_core::sc_in<std::uint64_t> coeff_imag_6{"coeff_imag_6"};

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
    rst_n.write(s[0] != 0);
    error_real.write(s[1]);
    error_imag.write(s[2]);
    data_real_0.write(s[3]);
    data_real_1.write(s[4]);
    data_real_2.write(s[5]);
    data_real_3.write(s[6]);
    data_real_4.write(s[7]);
    data_real_5.write(s[8]);
    data_real_6.write(s[9]);
    data_imag_0.write(s[10]);
    data_imag_1.write(s[11]);
    data_imag_2.write(s[12]);
    data_imag_3.write(s[13]);
    data_imag_4.write(s[14]);
    data_imag_5.write(s[15]);
    data_imag_6.write(s[16]);
  }

  void record(std::size_t index) {
    outs[index][0] = coeff_real_0.read();
    outs[index][1] = coeff_real_1.read();
    outs[index][2] = coeff_real_2.read();
    outs[index][3] = coeff_real_3.read();
    outs[index][4] = coeff_real_4.read();
    outs[index][5] = coeff_real_5.read();
    outs[index][6] = coeff_real_6.read();
    outs[index][7] = coeff_imag_0.read();
    outs[index][8] = coeff_imag_1.read();
    outs[index][9] = coeff_imag_2.read();
    outs[index][10] = coeff_imag_3.read();
    outs[index][11] = coeff_imag_4.read();
    outs[index][12] = coeff_imag_5.read();
    outs[index][13] = coeff_imag_6.read();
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

    std::cout << "[sc] coeff_update M_P: " << failures << " failure(s)\n";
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
      rq.rst_n = stim[static_cast<std::size_t>(n)][0];
      rq.error_real = stim[static_cast<std::size_t>(n)][1];
      rq.error_imag = stim[static_cast<std::size_t>(n)][2];
      rq.data_real_0 = stim[static_cast<std::size_t>(n)][3];
      rq.data_real_1 = stim[static_cast<std::size_t>(n)][4];
      rq.data_real_2 = stim[static_cast<std::size_t>(n)][5];
      rq.data_real_3 = stim[static_cast<std::size_t>(n)][6];
      rq.data_real_4 = stim[static_cast<std::size_t>(n)][7];
      rq.data_real_5 = stim[static_cast<std::size_t>(n)][8];
      rq.data_real_6 = stim[static_cast<std::size_t>(n)][9];
      rq.data_imag_0 = stim[static_cast<std::size_t>(n)][10];
      rq.data_imag_1 = stim[static_cast<std::size_t>(n)][11];
      rq.data_imag_2 = stim[static_cast<std::size_t>(n)][12];
      rq.data_imag_3 = stim[static_cast<std::size_t>(n)][13];
      rq.data_imag_4 = stim[static_cast<std::size_t>(n)][14];
      rq.data_imag_5 = stim[static_cast<std::size_t>(n)][15];
      rq.data_imag_6 = stim[static_cast<std::size_t>(n)][16];
      const Response want = CoeffUpdateContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.coeff_real_0 && outs[static_cast<std::size_t>(n)][1] == want.coeff_real_1 && outs[static_cast<std::size_t>(n)][2] == want.coeff_real_2 && outs[static_cast<std::size_t>(n)][3] == want.coeff_real_3 && outs[static_cast<std::size_t>(n)][4] == want.coeff_real_4 && outs[static_cast<std::size_t>(n)][5] == want.coeff_real_5 && outs[static_cast<std::size_t>(n)][6] == want.coeff_real_6 && outs[static_cast<std::size_t>(n)][7] == want.coeff_imag_0 && outs[static_cast<std::size_t>(n)][8] == want.coeff_imag_1 && outs[static_cast<std::size_t>(n)][9] == want.coeff_imag_2 && outs[static_cast<std::size_t>(n)][10] == want.coeff_imag_3 && outs[static_cast<std::size_t>(n)][11] == want.coeff_imag_4 && outs[static_cast<std::size_t>(n)][12] == want.coeff_imag_5 && outs[static_cast<std::size_t>(n)][13] == want.coeff_imag_6,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.coeff_real_0));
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
      rq.rst_n = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.error_real = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.error_imag = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      rq.data_real_0 = static_cast<std::uint64_t>(i * 5 + 3) & mask_of(kInputWidths[3]);
      rq.data_real_1 = static_cast<std::uint64_t>(i * 5 + 4) & mask_of(kInputWidths[4]);
      rq.data_real_2 = static_cast<std::uint64_t>(i * 5 + 5) & mask_of(kInputWidths[5]);
      rq.data_real_3 = static_cast<std::uint64_t>(i * 5 + 6) & mask_of(kInputWidths[6]);
      rq.data_real_4 = static_cast<std::uint64_t>(i * 5 + 7) & mask_of(kInputWidths[7]);
      rq.data_real_5 = static_cast<std::uint64_t>(i * 5 + 8) & mask_of(kInputWidths[8]);
      rq.data_real_6 = static_cast<std::uint64_t>(i * 5 + 9) & mask_of(kInputWidths[9]);
      rq.data_imag_0 = static_cast<std::uint64_t>(i * 5 + 10) & mask_of(kInputWidths[10]);
      rq.data_imag_1 = static_cast<std::uint64_t>(i * 5 + 11) & mask_of(kInputWidths[11]);
      rq.data_imag_2 = static_cast<std::uint64_t>(i * 5 + 12) & mask_of(kInputWidths[12]);
      rq.data_imag_3 = static_cast<std::uint64_t>(i * 5 + 13) & mask_of(kInputWidths[13]);
      rq.data_imag_4 = static_cast<std::uint64_t>(i * 5 + 14) & mask_of(kInputWidths[14]);
      rq.data_imag_5 = static_cast<std::uint64_t>(i * 5 + 15) & mask_of(kInputWidths[15]);
      rq.data_imag_6 = static_cast<std::uint64_t>(i * 5 + 16) & mask_of(kInputWidths[16]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = CoeffUpdateContractView<>::apply(ref, rq);
      expect(got.coeff_real_0 == want.coeff_real_0 && got.coeff_real_1 == want.coeff_real_1 && got.coeff_real_2 == want.coeff_real_2 && got.coeff_real_3 == want.coeff_real_3 && got.coeff_real_4 == want.coeff_real_4 && got.coeff_real_5 == want.coeff_real_5 && got.coeff_real_6 == want.coeff_real_6 && got.coeff_imag_0 == want.coeff_imag_0 && got.coeff_imag_1 == want.coeff_imag_1 && got.coeff_imag_2 == want.coeff_imag_2 && got.coeff_imag_3 == want.coeff_imag_3 && got.coeff_imag_4 == want.coeff_imag_4 && got.coeff_imag_5 == want.coeff_imag_5 && got.coeff_imag_6 == want.coeff_imag_6, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] coeff_update M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<std::uint64_t> error_real{"error_real"};
  sc_core::sc_signal<std::uint64_t> error_imag{"error_imag"};
  sc_core::sc_signal<std::uint64_t> data_real_0{"data_real_0"};
  sc_core::sc_signal<std::uint64_t> data_real_1{"data_real_1"};
  sc_core::sc_signal<std::uint64_t> data_real_2{"data_real_2"};
  sc_core::sc_signal<std::uint64_t> data_real_3{"data_real_3"};
  sc_core::sc_signal<std::uint64_t> data_real_4{"data_real_4"};
  sc_core::sc_signal<std::uint64_t> data_real_5{"data_real_5"};
  sc_core::sc_signal<std::uint64_t> data_real_6{"data_real_6"};
  sc_core::sc_signal<std::uint64_t> data_imag_0{"data_imag_0"};
  sc_core::sc_signal<std::uint64_t> data_imag_1{"data_imag_1"};
  sc_core::sc_signal<std::uint64_t> data_imag_2{"data_imag_2"};
  sc_core::sc_signal<std::uint64_t> data_imag_3{"data_imag_3"};
  sc_core::sc_signal<std::uint64_t> data_imag_4{"data_imag_4"};
  sc_core::sc_signal<std::uint64_t> data_imag_5{"data_imag_5"};
  sc_core::sc_signal<std::uint64_t> data_imag_6{"data_imag_6"};
  sc_core::sc_signal<std::uint64_t> coeff_real_0{"coeff_real_0"};
  sc_core::sc_signal<std::uint64_t> coeff_real_1{"coeff_real_1"};
  sc_core::sc_signal<std::uint64_t> coeff_real_2{"coeff_real_2"};
  sc_core::sc_signal<std::uint64_t> coeff_real_3{"coeff_real_3"};
  sc_core::sc_signal<std::uint64_t> coeff_real_4{"coeff_real_4"};
  sc_core::sc_signal<std::uint64_t> coeff_real_5{"coeff_real_5"};
  sc_core::sc_signal<std::uint64_t> coeff_real_6{"coeff_real_6"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_0{"coeff_imag_0"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_1{"coeff_imag_1"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_2{"coeff_imag_2"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_3{"coeff_imag_3"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_4{"coeff_imag_4"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_5{"coeff_imag_5"};
  sc_core::sc_signal<std::uint64_t> coeff_imag_6{"coeff_imag_6"};

  ScClock clock{"clock"};
  clock.clk(clk);

  CoeffUpdateCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst_n(rst_n);
  dut.error_real(error_real);
  dut.error_imag(error_imag);
  dut.data_real_0(data_real_0);
  dut.data_real_1(data_real_1);
  dut.data_real_2(data_real_2);
  dut.data_real_3(data_real_3);
  dut.data_real_4(data_real_4);
  dut.data_real_5(data_real_5);
  dut.data_real_6(data_real_6);
  dut.data_imag_0(data_imag_0);
  dut.data_imag_1(data_imag_1);
  dut.data_imag_2(data_imag_2);
  dut.data_imag_3(data_imag_3);
  dut.data_imag_4(data_imag_4);
  dut.data_imag_5(data_imag_5);
  dut.data_imag_6(data_imag_6);
  dut.coeff_real_0(coeff_real_0);
  dut.coeff_real_1(coeff_real_1);
  dut.coeff_real_2(coeff_real_2);
  dut.coeff_real_3(coeff_real_3);
  dut.coeff_real_4(coeff_real_4);
  dut.coeff_real_5(coeff_real_5);
  dut.coeff_real_6(coeff_real_6);
  dut.coeff_imag_0(coeff_imag_0);
  dut.coeff_imag_1(coeff_imag_1);
  dut.coeff_imag_2(coeff_imag_2);
  dut.coeff_imag_3(coeff_imag_3);
  dut.coeff_imag_4(coeff_imag_4);
  dut.coeff_imag_5(coeff_imag_5);
  dut.coeff_imag_6(coeff_imag_6);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.error_real(error_real);
  driver.error_imag(error_imag);
  driver.data_real_0(data_real_0);
  driver.data_real_1(data_real_1);
  driver.data_real_2(data_real_2);
  driver.data_real_3(data_real_3);
  driver.data_real_4(data_real_4);
  driver.data_real_5(data_real_5);
  driver.data_real_6(data_real_6);
  driver.data_imag_0(data_imag_0);
  driver.data_imag_1(data_imag_1);
  driver.data_imag_2(data_imag_2);
  driver.data_imag_3(data_imag_3);
  driver.data_imag_4(data_imag_4);
  driver.data_imag_5(data_imag_5);
  driver.data_imag_6(data_imag_6);
  driver.coeff_real_0(coeff_real_0);
  driver.coeff_real_1(coeff_real_1);
  driver.coeff_real_2(coeff_real_2);
  driver.coeff_real_3(coeff_real_3);
  driver.coeff_real_4(coeff_real_4);
  driver.coeff_real_5(coeff_real_5);
  driver.coeff_real_6(coeff_real_6);
  driver.coeff_imag_0(coeff_imag_0);
  driver.coeff_imag_1(coeff_imag_1);
  driver.coeff_imag_2(coeff_imag_2);
  driver.coeff_imag_3(coeff_imag_3);
  driver.coeff_imag_4(coeff_imag_4);
  driver.coeff_imag_5(coeff_imag_5);
  driver.coeff_imag_6(coeff_imag_6);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
CoeffUpdateArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] COEFF_UPDATE PAIR PASS\n"
                              : "[sc] COEFF_UPDATE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
