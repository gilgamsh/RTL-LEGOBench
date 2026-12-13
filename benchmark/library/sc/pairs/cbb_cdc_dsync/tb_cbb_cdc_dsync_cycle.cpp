// SPDX-License-Identifier: MIT
#include "cbb_cdc_dsync_arch.h"
#include "cbb_cdc_dsync_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_cdc_dsync;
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
  sc_core::sc_signal<uint64_t> s_sync_in;
  dut.sync_in(s_sync_in);
  twin.sync_in(s_sync_in);
  sc_core::sc_signal<uint64_t> s_sync_out;
  dut.sync_out(s_sync_out);
  sc_core::sc_signal<uint64_t> twin_sync_out;
  twin.sync_out(twin_sync_out);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 8) & 255;
    s_rst_n = x[0];
    s_sync_in = x[1];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_sync_out.read() != y[0]) {
      std::cerr << "cycle " << i << " sync_out " << s_sync_out.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (twin_sync_out.read() != s_sync_out.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_cdc_dsync 512 cycles\n";
  return 0;
}
