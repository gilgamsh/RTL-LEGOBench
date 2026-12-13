// SPDX-License-Identifier: MIT
#include "cbb_arb_wrap_arch.h"
#include "cbb_arb_wrap_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_arb_wrap;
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
  sc_core::sc_signal<uint64_t> s_upd;
  dut.upd(s_upd);
  twin.upd(s_upd);
  sc_core::sc_signal<uint64_t> s_req;
  dut.req(s_req);
  twin.req(s_req);
  sc_core::sc_signal<uint64_t> s_qos;
  dut.qos(s_qos);
  twin.qos(s_qos);
  sc_core::sc_signal<uint64_t> s_grt;
  dut.grt(s_grt);
  sc_core::sc_signal<uint64_t> twin_grt;
  twin.grt(twin_grt);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 17) & 1;
    x[2] = i < 70 ? 15 : (rng >> 8) & 15;
    x[3] = i < 70 ? 0 : (rng >> 20) & 255;
    s_rst_n = x[0];
    s_upd = x[1];
    s_req = x[2];
    s_qos = x[3];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_grt.read() != y[0]) {
      std::cerr << "cycle " << i << " grt " << s_grt.read() << " != " << y[0]
                << "\n";
      return 1;
    }
    if (twin_grt.read() != s_grt.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_arb_wrap 512 cycles\n";
  return 0;
}
