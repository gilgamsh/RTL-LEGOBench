// SPDX-License-Identifier: MIT
//
// Testbench for the phase_rotation companion pair.
//
//   1. drives the M_P companion and writes build/stim.txt (inputs per cycle)
//      plus build/sc_out.txt (M_P outputs per cycle) for the RTL co-simulation;
//   2. checks M_P against the M_A contract view on the same vectors;
//   3. re-checks hand-computed corner vectors (identity rotation, maxima).
//
// Cycle convention: inputs are driven at a clk negedge, registers commit at the
// next posedge, outputs are recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "phase_rotation_arch.h"
#include "phase_rotation_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::phase_rotation::Params;
using cbb_sc::phase_rotation::PhaseRotationArch;
using cbb_sc::phase_rotation::PhaseRotationContractView;
using cbb_sc::phase_rotation::PhaseRotationCycle;
using cbb_sc::phase_rotation::RotationRequest;
using cbb_sc::phase_rotation::RotationResponse;
using cbb_sc::phase_rotation::sign_extend;
using cbb_sc::phase_rotation::wrap_signed;

namespace {

constexpr int kNumVectors = 24;  // one vector per cycle; the model is memoryless
constexpr int kDrainCycles = 2;
constexpr int kNumCycles = kNumVectors + kDrainCycles;

struct Stim {
  std::uint64_t re = 0;
  std::uint64_t im = 0;
  std::uint64_t cs = 0;
  std::uint64_t sn = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x5EED01u;
  const std::uint64_t iw = mask_of(Params::kInDataWidth);
  const std::uint64_t cw = mask_of(Params::kCosWidth);

  int cycle = 0;
  // Corners first: zero, both extremes, identity rotation, 90-degree rotation.
  const Stim corners[] = {
      {0, 0, 0, 0},
      {iw, iw, cw, cw},                                        // +max
      {iw >> 1, iw >> 1, 1u << (Params::kCosWidth - 1), 1u << (Params::kCosWidth - 1)},  // -min
      {iw & 0x1F, iw & 0x07, cw & 0x7F, 0},                    // cos=max, sin=0
      {iw & 0x1F, iw & 0x07, 0, cw & 0x7F},                    // cos=0, sin=max
  };
  for (const Stim& s : corners) {
    if (cycle < kNumVectors) {
      stim[static_cast<std::size_t>(cycle++)] = s;
    }
  }
  for (; cycle < kNumVectors; ++cycle) {
    Stim s;
    s.re = lcg(state) & iw;
    s.im = lcg(state) & iw;
    s.cs = lcg(state) & cw;
    s.sn = lcg(state) & cw;
    stim[static_cast<std::size_t>(cycle)] = s;
  }
  // Drain with a known vector so the last recorded cycle is well defined.
  for (; cycle < kNumCycles; ++cycle) {
    stim[static_cast<std::size_t>(cycle)] = Stim{0, 0, cw & 0x7F, 0};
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
  sc_core::sc_out<std::uint64_t> data_re{"data_re"};
  sc_core::sc_out<std::uint64_t> data_im{"data_im"};
  sc_core::sc_out<std::uint64_t> cos_value{"cos_value"};
  sc_core::sc_out<std::uint64_t> sin_value{"sin_value"};
  sc_core::sc_in<std::uint64_t> out_re{"out_re"};
  sc_core::sc_in<std::uint64_t> out_im{"out_im"};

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
    data_re.write(s.re);
    data_im.write(s.im);
    cos_value.write(s.cs);
    sin_value.write(s.sn);
  }

  void record(std::size_t index) {
    outs_re[index] = out_re.read();
    outs_im[index] = out_im.read();
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs_re.assign(static_cast<std::size_t>(kNumCycles), 0);
    outs_im.assign(static_cast<std::size_t>(kNumCycles), 0);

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
    check_corner_vectors();

    std::cout << "[sc] phase_rotation M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " in_data_width=" << Params::kInDataWidth
       << " cos_width=" << Params::kCosWidth << " out_data_width=" << Params::kOutDataWidth
       << "\n";
    for (const Stim& s : stim) {
      char line[128];
      std::snprintf(line, sizeof(line), "%0*llx %0*llx %0*llx %0*llx\n",
                    (Params::kInDataWidth + 3) / 4, static_cast<unsigned long long>(s.re),
                    (Params::kInDataWidth + 3) / 4, static_cast<unsigned long long>(s.im),
                    (Params::kCosWidth + 3) / 4, static_cast<unsigned long long>(s.cs),
                    (Params::kCosWidth + 3) / 4, static_cast<unsigned long long>(s.sn));
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%0*llx %0*llx\n", (Params::kOutDataWidth + 3) / 4,
                    static_cast<unsigned long long>(outs_re[static_cast<std::size_t>(n)]),
                    (Params::kOutDataWidth + 3) / 4,
                    static_cast<unsigned long long>(outs_im[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  // M_A and M_P must agree on every cycle: out[n] = f(in[n]) for latency 1.
  void check_contract_view(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      RotationRequest request;
      request.data_re = stim[static_cast<std::size_t>(n)].re;
      request.data_im = stim[static_cast<std::size_t>(n)].im;
      request.cos_value = stim[static_cast<std::size_t>(n)].cs;
      request.sin_value = stim[static_cast<std::size_t>(n)].sn;
      const RotationResponse expected = PhaseRotationContractView<>::apply(request);
      const std::size_t i = static_cast<std::size_t>(n);
      expect(outs_re[i] == expected.data_re,
             "M_A/M_P data_re mismatch on cycle " + std::to_string(n) + ": m_p=0x" +
                 hex(outs_re[i]) + " m_a=0x" + hex(expected.data_re));
      expect(outs_im[i] == expected.data_im,
             "M_A/M_P data_im mismatch on cycle " + std::to_string(n) + ": m_p=0x" +
                 hex(outs_im[i]) + " m_a=0x" + hex(expected.data_im));
    }
  }

  void check_corner_vectors() {
    // cos=127 (0.992 in Q0.7), sin=0 -> output is the input sample scaled by
    // 127 and sign-extended; it is the Q0.7 unity rotation, not an exact pass.
    RotationRequest identity;
    identity.data_re = 0x1F;
    identity.data_im = 0x07;
    identity.cos_value = 0x7F;
    identity.sin_value = 0x00;
    const RotationResponse id = PhaseRotationContractView<>::apply(identity);
    expect(sign_extend(id.data_re, Params::kOutDataWidth) == 31 * 127,
           "M_A unity rotation real part");
    expect(sign_extend(id.data_im, Params::kOutDataWidth) == 7 * 127,
           "M_A unity rotation imaginary part");

    // Negative sample through the identity rotation.
    identity.data_re = mask_of(Params::kInDataWidth);  // -1
    identity.data_im = 0;
    const RotationResponse neg = PhaseRotationContractView<>::apply(identity);
    expect(sign_extend(neg.data_re, Params::kOutDataWidth) == -127,
           "M_A unity rotation of -1");

    // Saturating extremes: (127 + j127) * (127 + j0) fits NBW_SUM signed.
    identity.data_re = 0x7F;
    identity.data_im = 0x7F;
    const RotationResponse big = PhaseRotationContractView<>::apply(identity);
    expect(sign_extend(big.data_re, Params::kOutDataWidth) == 127 * 127,
           "M_A extreme positive real part");
    expect(sign_extend(big.data_im, Params::kOutDataWidth) == 127 * 127,
           "M_A extreme positive imaginary part");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> outs_re;
  std::vector<std::uint64_t> outs_im;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<RotationRequest> req{"req"};
  sc_core::sc_fifo_in<RotationResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int i = 0; i < 4; ++i) {
      RotationRequest request;
      request.data_re = static_cast<std::uint64_t>(i * 11 + 1) & 0xFF;
      request.data_im = static_cast<std::uint64_t>(i * 7 + 3) & 0xFF;
      request.cos_value = 0x7F;
      request.sin_value = 0x00;
      req.write(request);
      const RotationResponse got = rsp.read();
      const RotationResponse expected = PhaseRotationContractView<>::apply(request);
      if (got.data_re != expected.data_re || got.data_im != expected.data_im) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] phase_rotation M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<std::uint64_t> data_re{"data_re"};
  sc_core::sc_signal<std::uint64_t> data_im{"data_im"};
  sc_core::sc_signal<std::uint64_t> cos_value{"cos_value"};
  sc_core::sc_signal<std::uint64_t> sin_value{"sin_value"};
  sc_core::sc_signal<std::uint64_t> out_re{"out_re"};
  sc_core::sc_signal<std::uint64_t> out_im{"out_im"};

  ScClock clock{"clock"};
  clock.clk(clk);

  PhaseRotationCycle<> dut{"dut"};
  dut.clk(clk);
  dut.i_data_re(data_re);
  dut.i_data_im(data_im);
  dut.i_cos(cos_value);
  dut.i_sin(sin_value);
  dut.o_data_re(out_re);
  dut.o_data_im(out_im);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.data_re(data_re);
  driver.data_im(data_im);
  driver.cos_value(cos_value);
  driver.sin_value(sin_value);
  driver.out_re(out_re);
  driver.out_im(out_im);

  sc_core::sc_fifo<RotationRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<RotationResponse> arch_rsp{"arch_rsp", 4};
  PhaseRotationArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] PHASE_ROTATION PAIR PASS\n"
                              : "[sc] PHASE_ROTATION PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
