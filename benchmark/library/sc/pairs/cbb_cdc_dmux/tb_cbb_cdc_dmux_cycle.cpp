// SPDX-License-Identifier: MIT
#include "cbb_cdc_dmux_arch.h"
#include "cbb_cdc_dmux_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_cdc_dmux;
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
  sc_core::sc_signal<uint64_t> s_src_vld;
  dut.src_vld(s_src_vld);
  twin.src_vld(s_src_vld);
  sc_core::sc_signal<uint64_t> s_src_data;
  dut.src_data(s_src_data);
  twin.src_data(s_src_data);
  sc_core::sc_signal<uint64_t> s_dst_vld;
  dut.dst_vld(s_dst_vld);
  sc_core::sc_signal<uint64_t> twin_dst_vld;
  twin.dst_vld(twin_dst_vld);
  sc_core::sc_signal<uint64_t> s_dst_data;
  dut.dst_data(s_dst_data);
  sc_core::sc_signal<uint64_t> twin_dst_data;
  twin.dst_data(twin_dst_data);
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
    x[4] = (i % 64) < 32;
    x[5] = (i / 64) * 29;
    s_src_clk = x[0];
    s_dst_clk = x[1];
    s_src_rstn = x[2];
    s_dst_rstn = x[3];
    s_src_vld = x[4];
    s_src_data = x[5];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_dst_vld.read() != y[0]) {
      std::cerr << "cycle " << i << " dst_vld " << s_dst_vld.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_dst_data.read() != y[1]) {
      std::cerr << "cycle " << i << " dst_data " << s_dst_data.read()
                << " != " << y[1] << "\n";
      return 1;
    }
    if (twin_dst_vld.read() != s_dst_vld.read())
      return 2;
    if (twin_dst_data.read() != s_dst_data.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_cdc_dmux 512 cycles\n";
  return 0;
}
