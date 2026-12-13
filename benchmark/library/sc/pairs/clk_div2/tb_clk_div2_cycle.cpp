// SPDX-License-Identifier: MIT
#include "clk_div2_arch.h"
#include "clk_div2_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::clk_div2;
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
  sc_core::sc_signal<uint64_t> s_clk_0p5x;
  dut.clk_0p5x(s_clk_0p5x);
  sc_core::sc_signal<uint64_t> twin_clk_0p5x;
  twin.clk_0p5x(twin_clk_0p5x);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    s_rst_n = x[0];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_clk_0p5x.read() != y[0]) {
      std::cerr << "cycle " << i << " clk_0p5x " << s_clk_0p5x.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (twin_clk_0p5x.read() != s_clk_0p5x.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS clk_div2 512 cycles\n";
  return 0;
}
