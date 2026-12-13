// SPDX-License-Identifier: MIT
#include "cbb_arbmux_arch.h"
#include "cbb_arbmux_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_arbmux;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  Architecture arch;
  sc_core::sc_signal<bool> clk;
  dut.clk(clk);
  twin.clk(clk);
  sc_core::sc_signal<uint64_t> s_rst_n;
  dut.rst_n(s_rst_n);
  twin.rst_n(s_rst_n);
  sc_core::sc_signal<uint64_t> s_vld_s;
  dut.vld_s(s_vld_s);
  twin.vld_s(s_vld_s);
  sc_core::sc_signal<uint64_t> s_pld_s;
  dut.pld_s(s_pld_s);
  twin.pld_s(s_pld_s);
  sc_core::sc_signal<uint64_t> s_qos_s;
  dut.qos_s(s_qos_s);
  twin.qos_s(s_qos_s);
  sc_core::sc_signal<uint64_t> s_rdy_m;
  dut.rdy_m(s_rdy_m);
  twin.rdy_m(s_rdy_m);
  sc_core::sc_signal<uint64_t> s_rdy_s;
  dut.rdy_s(s_rdy_s);
  sc_core::sc_signal<uint64_t> twin_rdy_s;
  twin.rdy_s(twin_rdy_s);
  sc_core::sc_signal<uint64_t> s_vld_m;
  dut.vld_m(s_vld_m);
  sc_core::sc_signal<uint64_t> twin_vld_m;
  twin.vld_m(twin_vld_m);
  sc_core::sc_signal<uint64_t> s_pld_m;
  dut.pld_m(s_pld_m);
  sc_core::sc_signal<uint64_t> twin_pld_m;
  twin.pld_m(twin_pld_m);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 8) & 15;
    x[2] = (rng >> 16) & 255;
    x[3] = (rng >> 24) & 255;
    x[4] = (rng >> 3) & 1;
    s_rst_n = x[0];
    s_vld_s = x[1];
    s_pld_s = x[2];
    s_qos_s = x[3];
    s_rdy_m = x[4];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_rdy_s.read() != y[0]) {
      std::cerr << "cycle " << i << " rdy_s " << s_rdy_s.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_vld_m.read() != y[1]) {
      std::cerr << "cycle " << i << " vld_m " << s_vld_m.read()
                << " != " << y[1] << "\n";
      return 1;
    }
    if (s_pld_m.read() != y[2]) {
      std::cerr << "cycle " << i << " pld_m " << s_pld_m.read()
                << " != " << y[2] << "\n";
      return 1;
    }
    if (twin_rdy_s.read() != s_rdy_s.read())
      return 2;
    if (twin_vld_m.read() != s_vld_m.read())
      return 2;
    if (twin_pld_m.read() != s_pld_m.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_arbmux 512 cycles\n";
  return 0;
}
