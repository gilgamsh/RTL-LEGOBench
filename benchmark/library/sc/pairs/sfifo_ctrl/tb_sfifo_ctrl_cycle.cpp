// SPDX-License-Identifier: MIT
#include "sfifo_ctrl_arch.h"
#include "sfifo_ctrl_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::sfifo_ctrl;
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
  sc_core::sc_signal<uint64_t> s_fifo_wen;
  dut.fifo_wen(s_fifo_wen);
  twin.fifo_wen(s_fifo_wen);
  sc_core::sc_signal<uint64_t> s_fifo_ren;
  dut.fifo_ren(s_fifo_ren);
  twin.fifo_ren(s_fifo_ren);
  sc_core::sc_signal<uint64_t> s_cfg_fifo_afull_th;
  dut.cfg_fifo_afull_th(s_cfg_fifo_afull_th);
  twin.cfg_fifo_afull_th(s_cfg_fifo_afull_th);
  sc_core::sc_signal<uint64_t> s_cfg_fifo_aempty_th;
  dut.cfg_fifo_aempty_th(s_cfg_fifo_aempty_th);
  twin.cfg_fifo_aempty_th(s_cfg_fifo_aempty_th);
  sc_core::sc_signal<uint64_t> s_fifo_full;
  dut.fifo_full(s_fifo_full);
  sc_core::sc_signal<uint64_t> twin_fifo_full;
  twin.fifo_full(twin_fifo_full);
  sc_core::sc_signal<uint64_t> s_fifo_afull;
  dut.fifo_afull(s_fifo_afull);
  sc_core::sc_signal<uint64_t> twin_fifo_afull;
  twin.fifo_afull(twin_fifo_afull);
  sc_core::sc_signal<uint64_t> s_fifo_empty;
  dut.fifo_empty(s_fifo_empty);
  sc_core::sc_signal<uint64_t> twin_fifo_empty;
  twin.fifo_empty(twin_fifo_empty);
  sc_core::sc_signal<uint64_t> s_fifo_aempty;
  dut.fifo_aempty(s_fifo_aempty);
  sc_core::sc_signal<uint64_t> twin_fifo_aempty;
  twin.fifo_aempty(twin_fifo_aempty);
  sc_core::sc_signal<uint64_t> s_fifo_cnt;
  dut.fifo_cnt(s_fifo_cnt);
  sc_core::sc_signal<uint64_t> twin_fifo_cnt;
  twin.fifo_cnt(twin_fifo_cnt);
  sc_core::sc_signal<uint64_t> s_mem_wen;
  dut.mem_wen(s_mem_wen);
  sc_core::sc_signal<uint64_t> twin_mem_wen;
  twin.mem_wen(twin_mem_wen);
  sc_core::sc_signal<uint64_t> s_mem_waddr;
  dut.mem_waddr(s_mem_waddr);
  sc_core::sc_signal<uint64_t> twin_mem_waddr;
  twin.mem_waddr(twin_mem_waddr);
  sc_core::sc_signal<uint64_t> s_mem_ren;
  dut.mem_ren(s_mem_ren);
  sc_core::sc_signal<uint64_t> twin_mem_ren;
  twin.mem_ren(twin_mem_ren);
  sc_core::sc_signal<uint64_t> s_mem_raddr;
  dut.mem_raddr(s_mem_raddr);
  sc_core::sc_signal<uint64_t> twin_mem_raddr;
  twin.mem_raddr(twin_mem_raddr);
  sc_core::sc_signal<uint64_t> s_err_fifo_ilf;
  dut.err_fifo_ilf(s_err_fifo_ilf);
  sc_core::sc_signal<uint64_t> twin_err_fifo_ilf;
  twin.err_fifo_ilf(twin_err_fifo_ilf);
  sc_core::sc_signal<uint64_t> s_err_fifo_wof;
  dut.err_fifo_wof(s_err_fifo_wof);
  sc_core::sc_signal<uint64_t> twin_err_fifo_wof;
  twin.err_fifo_wof(twin_err_fifo_wof);
  sc_core::sc_signal<uint64_t> s_err_fifo_ruf;
  dut.err_fifo_ruf(s_err_fifo_ruf);
  sc_core::sc_signal<uint64_t> twin_err_fifo_ruf;
  twin.err_fifo_ruf(twin_err_fifo_ruf);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (i < 12) ? 1 : (rng >> 8) & 1;
    x[2] = (i < 12) ? 0 : (i < 24) ? 1 : (rng >> 9) & 1;
    x[3] = 2;
    x[4] = 1;
    s_rst_n = x[0];
    s_fifo_wen = x[1];
    s_fifo_ren = x[2];
    s_cfg_fifo_afull_th = x[3];
    s_cfg_fifo_aempty_th = x[4];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_fifo_full.read() != y[0]) {
      std::cerr << "cycle " << i << " fifo_full " << s_fifo_full.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_fifo_afull.read() != y[1]) {
      std::cerr << "cycle " << i << " fifo_afull " << s_fifo_afull.read()
                << " != " << y[1] << "\n";
      return 1;
    }
    if (s_fifo_empty.read() != y[2]) {
      std::cerr << "cycle " << i << " fifo_empty " << s_fifo_empty.read()
                << " != " << y[2] << "\n";
      return 1;
    }
    if (s_fifo_aempty.read() != y[3]) {
      std::cerr << "cycle " << i << " fifo_aempty " << s_fifo_aempty.read()
                << " != " << y[3] << "\n";
      return 1;
    }
    if (s_fifo_cnt.read() != y[4]) {
      std::cerr << "cycle " << i << " fifo_cnt " << s_fifo_cnt.read()
                << " != " << y[4] << "\n";
      return 1;
    }
    if (s_mem_wen.read() != y[5]) {
      std::cerr << "cycle " << i << " mem_wen " << s_mem_wen.read()
                << " != " << y[5] << "\n";
      return 1;
    }
    if (s_mem_waddr.read() != y[6]) {
      std::cerr << "cycle " << i << " mem_waddr " << s_mem_waddr.read()
                << " != " << y[6] << "\n";
      return 1;
    }
    if (s_mem_ren.read() != y[7]) {
      std::cerr << "cycle " << i << " mem_ren " << s_mem_ren.read()
                << " != " << y[7] << "\n";
      return 1;
    }
    if (s_mem_raddr.read() != y[8]) {
      std::cerr << "cycle " << i << " mem_raddr " << s_mem_raddr.read()
                << " != " << y[8] << "\n";
      return 1;
    }
    if (s_err_fifo_ilf.read() != y[9]) {
      std::cerr << "cycle " << i << " err_fifo_ilf " << s_err_fifo_ilf.read()
                << " != " << y[9] << "\n";
      return 1;
    }
    if (s_err_fifo_wof.read() != y[10]) {
      std::cerr << "cycle " << i << " err_fifo_wof " << s_err_fifo_wof.read()
                << " != " << y[10] << "\n";
      return 1;
    }
    if (s_err_fifo_ruf.read() != y[11]) {
      std::cerr << "cycle " << i << " err_fifo_ruf " << s_err_fifo_ruf.read()
                << " != " << y[11] << "\n";
      return 1;
    }
    if (twin_fifo_full.read() != s_fifo_full.read())
      return 2;
    if (twin_fifo_afull.read() != s_fifo_afull.read())
      return 2;
    if (twin_fifo_empty.read() != s_fifo_empty.read())
      return 2;
    if (twin_fifo_aempty.read() != s_fifo_aempty.read())
      return 2;
    if (twin_fifo_cnt.read() != s_fifo_cnt.read())
      return 2;
    if (twin_mem_wen.read() != s_mem_wen.read())
      return 2;
    if (twin_mem_waddr.read() != s_mem_waddr.read())
      return 2;
    if (twin_mem_ren.read() != s_mem_ren.read())
      return 2;
    if (twin_mem_raddr.read() != s_mem_raddr.read())
      return 2;
    if (twin_err_fifo_ilf.read() != s_err_fifo_ilf.read())
      return 2;
    if (twin_err_fifo_wof.read() != s_err_fifo_wof.read())
      return 2;
    if (twin_err_fifo_ruf.read() != s_err_fifo_ruf.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS sfifo_ctrl 512 cycles\n";
  return 0;
}
