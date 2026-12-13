// SPDX-License-Identifier: MIT
#include "arb_wrr_arch.h"
#include "arb_wrr_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::arb_wrr;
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
  sc_core::sc_signal<uint64_t> s_req;
  dut.req(s_req);
  twin.req(s_req);
  sc_core::sc_signal<uint64_t> s_sch_en;
  dut.sch_en(s_sch_en);
  twin.sch_en(s_sch_en);
  sc_core::sc_signal<uint64_t> s_cfg_weight;
  dut.cfg_weight(s_cfg_weight);
  twin.cfg_weight(s_cfg_weight);
  sc_core::sc_signal<uint64_t> s_req_exist;
  dut.req_exist(s_req_exist);
  sc_core::sc_signal<uint64_t> twin_req_exist;
  twin.req_exist(twin_req_exist);
  sc_core::sc_signal<uint64_t> s_gnt;
  dut.gnt(s_gnt);
  sc_core::sc_signal<uint64_t> twin_gnt;
  twin.gnt(twin_gnt);
  sc_core::sc_signal<uint64_t> s_gnt_hld;
  dut.gnt_hld(s_gnt_hld);
  sc_core::sc_signal<uint64_t> twin_gnt_hld;
  twin.gnt_hld(twin_gnt_hld);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = i < 100 ? 15 : (rng >> 8) & 15;
    x[2] = ((rng >> 18) & 1) && x[1];
    x[3] = 0x79;
    s_rst_n = x[0];
    s_req = x[1];
    s_sch_en = x[2];
    s_cfg_weight = x[3];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_req_exist.read() != y[0]) {
      std::cerr << "cycle " << i << " req_exist " << s_req_exist.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_gnt.read() != y[1]) {
      std::cerr << "cycle " << i << " gnt " << s_gnt.read() << " != " << y[1]
                << "\n";
      return 1;
    }
    if (s_gnt_hld.read() != y[2]) {
      std::cerr << "cycle " << i << " gnt_hld " << s_gnt_hld.read()
                << " != " << y[2] << "\n";
      return 1;
    }
    if (twin_req_exist.read() != s_req_exist.read())
      return 2;
    if (twin_gnt.read() != s_gnt.read())
      return 2;
    if (twin_gnt_hld.read() != s_gnt_hld.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS arb_wrr 512 cycles\n";
  return 0;
}
