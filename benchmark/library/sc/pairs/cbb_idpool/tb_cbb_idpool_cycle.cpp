// SPDX-License-Identifier: MIT
#include "cbb_idpool_arch.h"
#include "cbb_idpool_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_idpool;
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
  sc_core::sc_signal<uint64_t> s_alloc_id_en;
  dut.alloc_id_en(s_alloc_id_en);
  twin.alloc_id_en(s_alloc_id_en);
  sc_core::sc_signal<uint64_t> s_rls_id_en;
  dut.rls_id_en(s_rls_id_en);
  twin.rls_id_en(s_rls_id_en);
  sc_core::sc_signal<uint64_t> s_rls_id;
  dut.rls_id(s_rls_id);
  twin.rls_id(s_rls_id);
  sc_core::sc_signal<uint64_t> s_id_avail;
  dut.id_avail(s_id_avail);
  sc_core::sc_signal<uint64_t> twin_id_avail;
  twin.id_avail(twin_id_avail);
  sc_core::sc_signal<uint64_t> s_alloc_id;
  dut.alloc_id(s_alloc_id);
  sc_core::sc_signal<uint64_t> twin_alloc_id;
  twin.alloc_id(twin_alloc_id);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = i < 10 ? 1 : (rng >> 8) & 1;
    x[2] = i < 10 ? 0 : (rng >> 9) & 1;
    x[3] = (rng >> 16) & 3;
    s_rst_n = x[0];
    s_alloc_id_en = x[1];
    s_rls_id_en = x[2];
    s_rls_id = x[3];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_id_avail.read() != y[0]) {
      std::cerr << "cycle " << i << " id_avail " << s_id_avail.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_alloc_id.read() != y[1]) {
      std::cerr << "cycle " << i << " alloc_id " << s_alloc_id.read()
                << " != " << y[1] << "\n";
      return 1;
    }
    if (twin_id_avail.read() != s_id_avail.read())
      return 2;
    if (twin_alloc_id.read() != s_alloc_id.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_idpool 512 cycles\n";
  return 0;
}
