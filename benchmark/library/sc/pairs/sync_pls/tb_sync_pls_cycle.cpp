// SPDX-License-Identifier: MIT
#include "sync_pls_arch.h"
#include "sync_pls_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::sync_pls;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  Architecture arch;
  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<uint64_t> s_clk_src;
  dut.clk_src(s_clk_src);
  twin.clk_src(s_clk_src);
  sc_core::sc_signal<uint64_t> s_clk_dst;
  dut.clk_dst(s_clk_dst);
  twin.clk_dst(s_clk_dst);
  sc_core::sc_signal<uint64_t> s_rst_src_n;
  dut.rst_src_n(s_rst_src_n);
  twin.rst_src_n(s_rst_src_n);
  sc_core::sc_signal<uint64_t> s_rst_dst_n;
  dut.rst_dst_n(s_rst_dst_n);
  twin.rst_dst_n(s_rst_dst_n);
  sc_core::sc_signal<uint64_t> s_src_pls;
  dut.src_pls(s_src_pls);
  twin.src_pls(s_src_pls);
  sc_core::sc_signal<uint64_t> s_dst_rdy;
  dut.dst_rdy(s_dst_rdy);
  twin.dst_rdy(s_dst_rdy);
  sc_core::sc_signal<uint64_t> s_src_rdy;
  dut.src_rdy(s_src_rdy);
  sc_core::sc_signal<uint64_t> twin_src_rdy;
  twin.src_rdy(twin_src_rdy);
  sc_core::sc_signal<uint64_t> s_dst_pls;
  dut.dst_pls(s_dst_pls);
  sc_core::sc_signal<uint64_t> twin_dst_pls;
  twin.dst_pls(twin_dst_pls);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = (i % 4) < 2;
    x[1] = (i % 6) < 3;
    x[2] = x[3] = i > 7 && !(i >= 256 && i < 264);
    x[4] = (i % 80) < 32;
    x[5] = (i % 64) > 14;
    s_clk_src = x[0];
    s_clk_dst = x[1];
    s_rst_src_n = x[2];
    s_rst_dst_n = x[3];
    s_src_pls = x[4];
    s_dst_rdy = x[5];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_src_rdy.read() != y[0]) {
      std::cerr << "cycle " << i << " src_rdy " << s_src_rdy.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_dst_pls.read() != y[1]) {
      std::cerr << "cycle " << i << " dst_pls " << s_dst_pls.read()
                << " != " << y[1] << "\n";
      return 1;
    }
    if (twin_src_rdy.read() != s_src_rdy.read())
      return 2;
    if (twin_dst_pls.read() != s_dst_pls.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS sync_pls 512 cycles\n";
  return 0;
}
