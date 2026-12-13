// SPDX-License-Identifier: MIT
#include "sync_req_arch.h"
#include "sync_req_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::sync_req;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  Architecture arch;
  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<uint64_t> s_clk_src;
  dut.clk_src(s_clk_src);
  twin.clk_src(s_clk_src);
  sc_core::sc_signal<uint64_t> s_clk_dst;
  dut.clk_dst(s_clk_dst);
  twin.clk_dst(s_clk_dst);
  sc_core::sc_signal<uint64_t> s_rst_src_n;
  dut.rst_src_n(s_rst_src_n);
  twin.rst_src_n(s_rst_src_n);
  sc_core::sc_signal<uint64_t> s_rst_dst_n;
  dut.rst_dst_n(s_rst_dst_n);
  twin.rst_dst_n(s_rst_dst_n);
  sc_core::sc_signal<uint64_t> s_src_req;
  dut.src_req(s_src_req);
  twin.src_req(s_src_req);
  sc_core::sc_signal<uint64_t> s_src_info;
  dut.src_info(s_src_info);
  twin.src_info(s_src_info);
  sc_core::sc_signal<uint64_t> s_src_nfr;
  dut.src_nfr(s_src_nfr);
  twin.src_nfr(s_src_nfr);
  sc_core::sc_signal<uint64_t> s_dst_ack;
  dut.dst_ack(s_dst_ack);
  twin.dst_ack(s_dst_ack);
  sc_core::sc_signal<uint64_t> s_dst_resp;
  dut.dst_resp(s_dst_resp);
  twin.dst_resp(s_dst_resp);
  sc_core::sc_signal<uint64_t> s_src_ack;
  dut.src_ack(s_src_ack);
  sc_core::sc_signal<uint64_t> twin_src_ack;
  twin.src_ack(twin_src_ack);
  sc_core::sc_signal<uint64_t> s_src_resp;
  dut.src_resp(s_src_resp);
  sc_core::sc_signal<uint64_t> twin_src_resp;
  twin.src_resp(twin_src_resp);
  sc_core::sc_signal<uint64_t> s_dst_req;
  dut.dst_req(s_dst_req);
  sc_core::sc_signal<uint64_t> twin_dst_req;
  twin.dst_req(twin_dst_req);
  sc_core::sc_signal<uint64_t> s_dst_info;
  dut.dst_info(s_dst_info);
  sc_core::sc_signal<uint64_t> twin_dst_info;
  twin.dst_info(twin_dst_info);
  sc_core::sc_signal<uint64_t> s_dst_nfr;
  dut.dst_nfr(s_dst_nfr);
  sc_core::sc_signal<uint64_t> twin_dst_nfr;
  twin.dst_nfr(twin_dst_nfr);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  uint32_t rng = 0x18243;
  bool active = false;
  unsigned transaction = 0;
  for (unsigned i = 0; i < 512; ++i) {
    rng = rng * 1664525u + 1013904223u;
    Input x{};
    x[0] = (i % 4) < 2;
    x[1] = (i % 6) < 3;
    x[2] = x[3] = i > 7 && !(i >= 256 && i < 264);
    if (!x[2])
      active = false;
    else if (s_src_ack.read())
      active = false;
    else if ((i % 100) == 12 && !active) {
      active = true;
      ++transaction;
    }
    x[4] = active;
    x[5] = transaction * 17;
    x[6] = transaction & 1;
    x[7] = (i % 28) > 10;
    x[8] = x[5] ^ 90;
    s_clk_src = x[0];
    s_clk_dst = x[1];
    s_rst_src_n = x[2];
    s_rst_dst_n = x[3];
    s_src_req = x[4];
    s_src_info = x[5];
    s_src_nfr = x[6];
    s_dst_ack = x[7];
    s_dst_resp = x[8];
    clk = false;
    sc_core::sc_start(2, sc_core::SC_NS);
    clk = true;
    sc_core::sc_start(2, sc_core::SC_NS);
    Architecture isolated;
    isolated.step(Input{});
    auto y = arch.step(x);
    if (s_src_ack.read() != y[0]) {
      std::cerr << "cycle " << i << " src_ack " << s_src_ack.read()
                << " != " << y[0] << "\n";
      return 1;
    }
    if (s_src_resp.read() != y[1]) {
      std::cerr << "cycle " << i << " src_resp " << s_src_resp.read()
                << " != " << y[1] << "\n";
      return 1;
    }
    if (s_dst_req.read() != y[2]) {
      std::cerr << "cycle " << i << " dst_req " << s_dst_req.read()
                << " != " << y[2] << "\n";
      return 1;
    }
    if (s_dst_info.read() != y[3]) {
      std::cerr << "cycle " << i << " dst_info " << s_dst_info.read()
                << " != " << y[3] << "\n";
      return 1;
    }
    if (s_dst_nfr.read() != y[4]) {
      std::cerr << "cycle " << i << " dst_nfr " << s_dst_nfr.read()
                << " != " << y[4] << "\n";
      return 1;
    }
    if (twin_src_ack.read() != s_src_ack.read())
      return 2;
    if (twin_src_resp.read() != s_src_resp.read())
      return 2;
    if (twin_dst_req.read() != s_dst_req.read())
      return 2;
    if (twin_dst_info.read() != s_dst_info.read())
      return 2;
    if (twin_dst_nfr.read() != s_dst_nfr.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS sync_req 512 cycles\n";
  return 0;
}
