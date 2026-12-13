// SPDX-License-Identifier: MIT
#include "meta_dff_wrap_arch.h"
#include "meta_dff_wrap_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::meta_dff_wrap;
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
  sc_core::sc_signal<uint64_t> s_d;
  dut.d(s_d);
  twin.d(s_d);
  sc_core::sc_signal<uint64_t> s_q;
  dut.q(s_q);
  sc_core::sc_signal<uint64_t> twin_q;
  twin.q(twin_q);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 8) & 1;
    s_rst_n = x[0];
    s_d = x[1];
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
    if (twin_q.read() != s_q.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS meta_dff_wrap 512 cycles\n";
  return 0;
}
