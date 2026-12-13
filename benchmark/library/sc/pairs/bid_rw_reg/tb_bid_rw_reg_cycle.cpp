// SPDX-License-Identifier: MIT
#include "bid_rw_reg_arch.h"
#include "bid_rw_reg_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::bid_rw_reg;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  Architecture arch;
  sc_core::sc_signal<bool> clk;
  dut.clk(clk);
  twin.clk(clk);
  sc_core::sc_signal<uint64_t> s_rst_cfg_n;
  dut.rst_cfg_n(s_rst_cfg_n);
  twin.rst_cfg_n(s_rst_cfg_n);
  sc_core::sc_signal<uint64_t> s_cs;
  dut.cs(s_cs);
  twin.cs(s_cs);
  sc_core::sc_signal<uint64_t> s_re;
  dut.re(s_re);
  twin.re(s_re);
  sc_core::sc_signal<uint64_t> s_we;
  dut.we(s_we);
  twin.we(s_we);
  sc_core::sc_signal<uint64_t> s_wd;
  dut.wd(s_wd);
  twin.wd(s_wd);
  sc_core::sc_signal<uint64_t> s_bwe;
  dut.bwe(s_bwe);
  twin.bwe(s_bwe);
  sc_core::sc_signal<uint64_t> s_bwd;
  dut.bwd(s_bwd);
  twin.bwd(s_bwd);
  sc_core::sc_signal<uint64_t> s_q;
  dut.q(s_q);
  sc_core::sc_signal<uint64_t> twin_q;
  twin.q(twin_q);
  sc_core::sc_signal<uint64_t> s_fwe;
  dut.fwe(s_fwe);
  sc_core::sc_signal<uint64_t> twin_fwe;
  twin.fwe(twin_fwe);
  sc_core::sc_signal<uint64_t> s_fre;
  dut.fre(s_fre);
  sc_core::sc_signal<uint64_t> twin_fre;
  twin.fre(twin_fre);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 1) & 1;
    x[2] = (rng >> 2) & 1;
    x[3] = (rng >> 3) & 1;
    x[4] = (rng >> 8) & 255;
    x[5] = (rng >> 4) & 1;
    x[6] = (rng >> 16) & 255;
    s_rst_cfg_n = x[0];
    s_cs = x[1];
    s_re = x[2];
    s_we = x[3];
    s_wd = x[4];
    s_bwe = x[5];
    s_bwd = x[6];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_q.read() != y[0]) {
      std::cerr << "cycle " << i << " q " << s_q.read() << " != " << y[0]
                << "\n";
      return 1;
    }
    if (s_fwe.read() != y[1]) {
      std::cerr << "cycle " << i << " fwe " << s_fwe.read() << " != " << y[1]
                << "\n";
      return 1;
    }
    if (s_fre.read() != y[2]) {
      std::cerr << "cycle " << i << " fre " << s_fre.read() << " != " << y[2]
                << "\n";
      return 1;
    }
    if (twin_q.read() != s_q.read())
      return 2;
    if (twin_fwe.read() != s_fwe.read())
      return 2;
    if (twin_fre.read() != s_fre.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS bid_rw_reg 512 cycles\n";
  return 0;
}
