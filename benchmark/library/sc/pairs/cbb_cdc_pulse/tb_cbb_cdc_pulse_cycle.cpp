// SPDX-License-Identifier: MIT
#include "cbb_cdc_pulse_arch.h"
#include "cbb_cdc_pulse_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_cdc_pulse;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  Architecture arch;
  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<uint64_t> s_src_clk;
  dut.src_clk(s_src_clk);
  twin.src_clk(s_src_clk);
  sc_core::sc_signal<uint64_t> s_dst_clk;
  dut.dst_clk(s_dst_clk);
  twin.dst_clk(s_dst_clk);
  sc_core::sc_signal<uint64_t> s_src_rstn;
  dut.src_rstn(s_src_rstn);
  twin.src_rstn(s_src_rstn);
  sc_core::sc_signal<uint64_t> s_dst_rstn;
  dut.dst_rstn(s_dst_rstn);
  twin.dst_rstn(s_dst_rstn);
  sc_core::sc_signal<uint64_t> s_src_pulse;
  dut.src_pulse(s_src_pulse);
  twin.src_pulse(s_src_pulse);
  sc_core::sc_signal<uint64_t> s_dst_pulse;
  dut.dst_pulse(s_dst_pulse);
  sc_core::sc_signal<uint64_t> twin_dst_pulse;
  twin.dst_pulse(twin_dst_pulse);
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
    x[4] = i % 40 < 4;
    s_src_clk = x[0];
    s_dst_clk = x[1];
    s_src_rstn = x[2];
    s_dst_rstn = x[3];
    s_src_pulse = x[4];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_dst_pulse.read() != y[0]) {
      std::cerr << "cycle " << i << " dst_pulse " << s_dst_pulse.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (twin_dst_pulse.read() != s_dst_pulse.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_cdc_pulse 512 cycles\n";
  return 0;
}
