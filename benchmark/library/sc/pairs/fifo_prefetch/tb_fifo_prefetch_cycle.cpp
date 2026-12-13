// SPDX-License-Identifier: MIT
#include "fifo_prefetch_arch.h"
#include "fifo_prefetch_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::fifo_prefetch;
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
  sc_core::sc_signal<uint64_t> s_raw_fifo_empty;
  dut.raw_fifo_empty(s_raw_fifo_empty);
  twin.raw_fifo_empty(s_raw_fifo_empty);
  sc_core::sc_signal<uint64_t> s_zrl_fifo_ren;
  dut.zrl_fifo_ren(s_zrl_fifo_ren);
  twin.zrl_fifo_ren(s_zrl_fifo_ren);
  sc_core::sc_signal<uint64_t> s_mem_rdata;
  dut.mem_rdata(s_mem_rdata);
  twin.mem_rdata(s_mem_rdata);
  sc_core::sc_signal<uint64_t> s_raw_fifo_ren;
  dut.raw_fifo_ren(s_raw_fifo_ren);
  sc_core::sc_signal<uint64_t> twin_raw_fifo_ren;
  twin.raw_fifo_ren(twin_raw_fifo_ren);
  sc_core::sc_signal<uint64_t> s_zrl_fifo_empty;
  dut.zrl_fifo_empty(s_zrl_fifo_empty);
  sc_core::sc_signal<uint64_t> twin_zrl_fifo_empty;
  twin.zrl_fifo_empty(twin_zrl_fifo_empty);
  sc_core::sc_signal<uint64_t> s_zrl_fifo_rdata;
  dut.zrl_fifo_rdata(s_zrl_fifo_rdata);
  sc_core::sc_signal<uint64_t> twin_zrl_fifo_rdata;
  twin.zrl_fifo_rdata(twin_zrl_fifo_rdata);
  sc_core::sc_signal<uint64_t> s_zrl_fifo_ruf;
  dut.zrl_fifo_ruf(s_zrl_fifo_ruf);
  sc_core::sc_signal<uint64_t> twin_zrl_fifo_ruf;
  twin.zrl_fifo_ruf(twin_zrl_fifo_ruf);
  sc_core::sc_signal<uint64_t> s_mem_rdpl_ce;
  dut.mem_rdpl_ce(s_mem_rdpl_ce);
  sc_core::sc_signal<uint64_t> twin_mem_rdpl_ce;
  twin.mem_rdpl_ce(twin_mem_rdpl_ce);
  sc_core::sc_signal<uint64_t> s_prefetch_cnt;
  dut.prefetch_cnt(s_prefetch_cnt);
  sc_core::sc_signal<uint64_t> twin_prefetch_cnt;
  twin.prefetch_cnt(twin_prefetch_cnt);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 8) & 1;
    x[2] = (rng >> 9) & 1;
    x[3] = (rng >> 16) & 255;
    s_rst_n = x[0];
    s_raw_fifo_empty = x[1];
    s_zrl_fifo_ren = x[2];
    s_mem_rdata = x[3];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_raw_fifo_ren.read() != y[0]) {
      std::cerr << "cycle " << i << " raw_fifo_ren " << s_raw_fifo_ren.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_zrl_fifo_empty.read() != y[1]) {
      std::cerr << "cycle " << i << " zrl_fifo_empty "
                << s_zrl_fifo_empty.read() << " != " << y[1] << "\n";
      return 1;
    }
    if (s_zrl_fifo_rdata.read() != y[2]) {
      std::cerr << "cycle " << i << " zrl_fifo_rdata "
                << s_zrl_fifo_rdata.read() << " != " << y[2] << "\n";
      return 1;
    }
    if (s_zrl_fifo_ruf.read() != y[3]) {
      std::cerr << "cycle " << i << " zrl_fifo_ruf " << s_zrl_fifo_ruf.read()
                << " != " << y[3] << "\n";
      return 1;
    }
    if (s_mem_rdpl_ce.read() != y[4]) {
      std::cerr << "cycle " << i << " mem_rdpl_ce " << s_mem_rdpl_ce.read()
                << " != " << y[4] << "\n";
      return 1;
    }
    if (s_prefetch_cnt.read() != y[5]) {
      std::cerr << "cycle " << i << " prefetch_cnt " << s_prefetch_cnt.read()
                << " != " << y[5] << "\n";
      return 1;
    }
    if (twin_raw_fifo_ren.read() != s_raw_fifo_ren.read())
      return 2;
    if (twin_zrl_fifo_empty.read() != s_zrl_fifo_empty.read())
      return 2;
    if (twin_zrl_fifo_rdata.read() != s_zrl_fifo_rdata.read())
      return 2;
    if (twin_zrl_fifo_ruf.read() != s_zrl_fifo_ruf.read())
      return 2;
    if (twin_mem_rdpl_ce.read() != s_mem_rdpl_ce.read())
      return 2;
    if (twin_prefetch_cnt.read() != s_prefetch_cnt.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS fifo_prefetch 512 cycles\n";
  return 0;
}
