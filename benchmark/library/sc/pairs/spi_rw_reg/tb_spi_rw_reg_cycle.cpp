// SPDX-License-Identifier: MIT
#include "spi_rw_reg_arch.h"
#include "spi_rw_reg_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::spi_rw_reg;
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
  sc_core::sc_signal<uint64_t> s_sdi;
  dut.sdi(s_sdi);
  twin.sdi(s_sdi);
  sc_core::sc_signal<uint64_t> s_spi_en;
  dut.spi_en(s_spi_en);
  twin.spi_en(s_spi_en);
  sc_core::sc_signal<uint64_t> s_spi_frm;
  dut.spi_frm(s_spi_frm);
  twin.spi_frm(s_spi_frm);
  sc_core::sc_signal<uint64_t> s_spi_frm_fwe;
  dut.spi_frm_fwe(s_spi_frm_fwe);
  twin.spi_frm_fwe(s_spi_frm_fwe);
  sc_core::sc_signal<uint64_t> s_csn;
  dut.csn(s_csn);
  sc_core::sc_signal<uint64_t> twin_csn;
  twin.csn(twin_csn);
  sc_core::sc_signal<uint64_t> s_sck;
  dut.sck(s_sck);
  sc_core::sc_signal<uint64_t> twin_sck;
  twin.sck(twin_sck);
  sc_core::sc_signal<uint64_t> s_sdo;
  dut.sdo(s_sdo);
  sc_core::sc_signal<uint64_t> twin_sdo;
  twin.sdo(twin_sdo);
  sc_core::sc_signal<uint64_t> s_sdoe;
  dut.sdoe(s_sdoe);
  sc_core::sc_signal<uint64_t> twin_sdoe;
  twin.sdoe(twin_sdoe);
  sc_core::sc_signal<uint64_t> s_spi_frm_bwd;
  dut.spi_frm_bwd(s_spi_frm_bwd);
  sc_core::sc_signal<uint64_t> twin_spi_frm_bwd;
  twin.spi_frm_bwd(twin_spi_frm_bwd);
  sc_core::sc_signal<uint64_t> s_spi_frm_bwe;
  dut.spi_frm_bwe(s_spi_frm_bwe);
  sc_core::sc_signal<uint64_t> twin_spi_frm_bwe;
  twin.spi_frm_bwe(twin_spi_frm_bwe);
  sc_core::sc_signal<uint64_t> s_spi_busy;
  dut.spi_busy(s_spi_busy);
  sc_core::sc_signal<uint64_t> twin_spi_busy;
  twin.spi_busy(twin_spi_busy);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = i > 1 && i != 257;
    x[1] = (rng >> 8) & 1;
    x[2] = 1;
    x[3] = (i / 64) % 2 ? 0x93 : 0x35;
    x[4] = (i % 64) == 8;
    s_rst_n = x[0];
    s_sdi = x[1];
    s_spi_en = x[2];
    s_spi_frm = x[3];
    s_spi_frm_fwe = x[4];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_csn.read() != y[0]) {
      std::cerr << "cycle " << i << " csn " << s_csn.read() << " != " << y[0]
                << "\n";
      return 1;
    }
    if (s_sck.read() != y[1]) {
      std::cerr << "cycle " << i << " sck " << s_sck.read() << " != " << y[1]
                << "\n";
      return 1;
    }
    if (s_sdo.read() != y[2]) {
      std::cerr << "cycle " << i << " sdo " << s_sdo.read() << " != " << y[2]
                << "\n";
      return 1;
    }
    if (s_sdoe.read() != y[3]) {
      std::cerr << "cycle " << i << " sdoe " << s_sdoe.read() << " != " << y[3]
                << "\n";
      return 1;
    }
    if (s_spi_frm_bwd.read() != y[4]) {
      std::cerr << "cycle " << i << " spi_frm_bwd " << s_spi_frm_bwd.read()
                << " != " << y[4] << "\n";
      return 1;
    }
    if (s_spi_frm_bwe.read() != y[5]) {
      std::cerr << "cycle " << i << " spi_frm_bwe " << s_spi_frm_bwe.read()
                << " != " << y[5] << "\n";
      return 1;
    }
    if (s_spi_busy.read() != y[6]) {
      std::cerr << "cycle " << i << " spi_busy " << s_spi_busy.read()
                << " != " << y[6] << "\n";
      return 1;
    }
    if (twin_csn.read() != s_csn.read())
      return 2;
    if (twin_sck.read() != s_sck.read())
      return 2;
    if (twin_sdo.read() != s_sdo.read())
      return 2;
    if (twin_sdoe.read() != s_sdoe.read())
      return 2;
    if (twin_spi_frm_bwd.read() != s_spi_frm_bwd.read())
      return 2;
    if (twin_spi_frm_bwe.read() != s_spi_frm_bwe.read())
      return 2;
    if (twin_spi_busy.read() != s_spi_busy.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS spi_rw_reg 512 cycles\n";
  return 0;
}
