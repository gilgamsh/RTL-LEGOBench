// SPDX-License-Identifier: MIT

// Testbench for the adder_2d_layers companion pair.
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

#include "adder_2d_layers_arch.h"
#include "adder_2d_layers_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::mask_of;
using cbb_sc::adder_2d_layers::Params;
using cbb_sc::adder_2d_layers::Adder2dLayersArch;
using cbb_sc::adder_2d_layers::Adder2dLayersContractView;
using cbb_sc::adder_2d_layers::Adder2dLayersCycle;
using cbb_sc::adder_2d_layers::Request;
using cbb_sc::adder_2d_layers::Response;
using cbb_sc::adder_2d_layers::State;
using cbb_sc::adder_2d_layers::Adder2dLayersContractView;

namespace {
constexpr int kNumCycles = 40;
constexpr int kNumInputs = 3;
constexpr int kInputWidths[kNumInputs] = {1, Params::kNbwIn * Params::kNsIn, Params::kNbwIn * Params::kNsIn};
constexpr int kNumOutputs = 3;
constexpr int kOutputWidths[kNumOutputs] = {Params::kNbwAdderTreeOut, Params::kNbwAdderTreeOut, Params::kNbwEnergy};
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
  const std::uint64_t m1 = mask_of(Params::kNbwIn * Params::kNsIn);
  const std::uint64_t m2 = mask_of(Params::kNbwIn * Params::kNsIn);
  int cycle = 0;
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x0ull & m1;
    s[2] = 0x0ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE6E9D6A12A8161E5ull & m1;
    s[2] = 0x62B8A158E9F0FCF8ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE57B47B993F3CFC7ull & m1;
    s[2] = 0x4890AFE0B0AC88B8ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x46DB76078D954E50ull & m1;
    s[2] = 0xDA1A4658622FF19Bull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xC36492ADBB4BB95Cull & m1;
    s[2] = 0x26355459390C87Cull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3FC31A98C7FD59A0ull & m1;
    s[2] = 0xFF72B36BA95D5EC7ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0xAB254C20F7B6A0DCull & m1;
    s[2] = 0x8AC8FD3B46A42223ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0xEDD6CD0C3626FD2Bull & m1;
    s[2] = 0x3FB43212AFA633BEull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x0ull & m0;
    s[1] = 0x609341E646E6F2BCull & m1;
    s[2] = 0xB43C6868E5BF41F2ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB0F2B5D2A7977BACull & m1;
    s[2] = 0x9573164A9EEB0203ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1EAC708B0F3B5607ull & m1;
    s[2] = 0x96772783C8C8D276ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6EBEB44008731892ull & m1;
    s[2] = 0x48266838DDEC9D4Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xBC1DD3D8D74EC826ull & m1;
    s[2] = 0x129D9CA5374379D5ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5C367095B9EABB84ull & m1;
    s[2] = 0x79A5C140BB7AA441ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x8E24341020003F96ull & m1;
    s[2] = 0x4BEE4F7AB81FE96ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1943AAF51FAF3B70ull & m1;
    s[2] = 0x24C23874E9C8E380ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE69C9CFDB058928Dull & m1;
    s[2] = 0x2D808C68FAE19A66ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x443D65EC0DB41C81ull & m1;
    s[2] = 0x39AE678D515B5B07ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6ACEAC69EB1C2E0ull & m1;
    s[2] = 0x93E9F59B9BB36F0Aull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x6F5567212E9D7AAFull & m1;
    s[2] = 0xCBEEAC87E345923Aull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xEB12942D8B60441ull & m1;
    s[2] = 0x664288D84D299E5Eull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x1B517272255A3355ull & m1;
    s[2] = 0x17F0E77DAAEBB686ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x5812369683DADA3ull & m1;
    s[2] = 0xA80F5FBAA9D0A2A3ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xDC083C637E4695D1ull & m1;
    s[2] = 0x3AFBB5FC65133757ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x15FC0D51058BD2BBull & m1;
    s[2] = 0x13EF16DD228C092Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xF21B8CA8755AD4F6ull & m1;
    s[2] = 0x66DF288EBA6C1E33ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x88457B9C6CF85782ull & m1;
    s[2] = 0x479D6F39BE93BA2Aull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x73114388A2F7F42ull & m1;
    s[2] = 0x3A5C5A7E15EC917ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x76B83ED8A7B5DBECull & m1;
    s[2] = 0x2D23ED4952661AC7ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xCEA155D123892F62ull & m1;
    s[2] = 0xB7591F2810D3AF43ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB8626F980A22FBF9ull & m1;
    s[2] = 0xAE9B3DEEDCCBBD13ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xDA099928DFE5395Bull & m1;
    s[2] = 0xD6BAD644C059C089ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xFC8DC44F1BFD008Aull & m1;
    s[2] = 0xB485782CA916E2B0ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xE513324D20AE04B9ull & m1;
    s[2] = 0x69CB455DE399EDEBull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xB5B96ADEA7CAD5CDull & m1;
    s[2] = 0x15D748AABFE6F1FCull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x876A2D839BEB204Cull & m1;
    s[2] = 0x99E9EAFE6B1B028Aull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x19775AB3D930F04Cull & m1;
    s[2] = 0xF1FE34E4F6308319ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x3879DBA43DE38E8Cull & m1;
    s[2] = 0x5CFA76C56FF8A49Full & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0x75ABB1C3BBC17F89ull & m1;
    s[2] = 0xB8D74119AE116FD0ull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  {
    Stim s{};
    s[0] = 0x1ull & m0;
    s[1] = 0xC9F6F009691DEC50ull & m1;
    s[2] = 0x153F00A973342E0Dull & m2;
    stim[static_cast<std::size_t>(cycle++)] = s;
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
  sc_core::sc_out<std::uint64_t> i_enable{"i_enable"};
  sc_core::sc_out<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_out<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_in<std::uint64_t> o_data_i{"o_data_i"};
  sc_core::sc_in<std::uint64_t> o_data_q{"o_data_q"};
  sc_core::sc_in<std::uint64_t> o_energy{"o_energy"};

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
    i_enable.write(s[0]);
    i_data_i.write(s[1]);
    i_data_q.write(s[2]);
  }

  void record(std::size_t index) {
    outs[index][0] = o_data_i.read();
    outs[index][1] = o_data_q.read();
    outs[index][2] = o_energy.read();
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

    std::cout << "[sc] adder_2d_layers M_P: " << failures << " failure(s)\n";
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
      rq.i_enable = stim[static_cast<std::size_t>(n)][0];
      rq.i_data_i = stim[static_cast<std::size_t>(n)][1];
      rq.i_data_q = stim[static_cast<std::size_t>(n)][2];
      const Response want = Adder2dLayersContractView<>::apply(ref, rq);
      expect(outs[static_cast<std::size_t>(n)][0] == want.o_data_i && outs[static_cast<std::size_t>(n)][1] == want.o_data_q && outs[static_cast<std::size_t>(n)][2] == want.o_energy,
             "M_A/M_P mismatch on cycle " + std::to_string(n) + " m_p=" + hex(outs[static_cast<std::size_t>(n)][0]) + " m_a=" + hex(want.o_data_i));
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
      rq.i_enable = static_cast<std::uint64_t>(i * 5 + 0) & mask_of(kInputWidths[0]);
      rq.i_data_i = static_cast<std::uint64_t>(i * 5 + 1) & mask_of(kInputWidths[1]);
      rq.i_data_q = static_cast<std::uint64_t>(i * 5 + 2) & mask_of(kInputWidths[2]);
      req.write(rq);
      const Response got = rsp.read();
      const Response want = Adder2dLayersContractView<>::apply(ref, rq);
      expect(got.o_data_i == want.o_data_i && got.o_data_q == want.o_data_q && got.o_energy == want.o_energy, "M_A wrapper transaction " + std::to_string(i));
    }
    std::cout << "[sc] adder_2d_layers M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> i_enable{"i_enable"};
  sc_core::sc_signal<std::uint64_t> i_data_i{"i_data_i"};
  sc_core::sc_signal<std::uint64_t> i_data_q{"i_data_q"};
  sc_core::sc_signal<std::uint64_t> o_data_i{"o_data_i"};
  sc_core::sc_signal<std::uint64_t> o_data_q{"o_data_q"};
  sc_core::sc_signal<std::uint64_t> o_energy{"o_energy"};

  ScClock clock{"clock"};
  clock.clk(clk);

  Adder2dLayersCycle<> dut{"dut"};
  dut.clk(clk);
  dut.i_enable(i_enable);
  dut.i_data_i(i_data_i);
  dut.i_data_q(i_data_q);
  dut.o_data_i(o_data_i);
  dut.o_data_q(o_data_q);
  dut.o_energy(o_energy);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.i_enable(i_enable);
  driver.i_data_i(i_data_i);
  driver.i_data_q(i_data_q);
  driver.o_data_i(o_data_i);
  driver.o_data_q(o_data_q);
  driver.o_energy(o_energy);

  sc_core::sc_fifo<Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Response> arch_rsp{"arch_rsp", 4};
Adder2dLayersArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] ADDER_2D_LAYERS PAIR PASS\n"
                              : "[sc] ADDER_2D_LAYERS PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
