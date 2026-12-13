// SPDX-License-Identifier: MIT
#include "arb_sp_arch.h"
#include "arb_sp_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::arb_sp;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  sc_core::sc_signal<uint64_t> s_req;
  dut.req(s_req);
  twin.req(s_req);
  sc_core::sc_signal<uint64_t> s_req_exist;
  dut.req_exist(s_req_exist);
  sc_core::sc_signal<uint64_t> twin_req_exist;
  twin.req_exist(twin_req_exist);
  sc_core::sc_signal<uint64_t> s_gnt_pos;
  dut.gnt_pos(s_gnt_pos);
  sc_core::sc_signal<uint64_t> twin_gnt_pos;
  twin.gnt_pos(twin_gnt_pos);
  sc_core::sc_signal<uint64_t> s_gnt;
  dut.gnt(s_gnt);
  sc_core::sc_signal<uint64_t> twin_gnt;
  twin.gnt(twin_gnt);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  for (unsigned i = 0; i < 16; ++i) {
    Input x{};
    uint64_t bits = i;
    x[0] = bits & 15;
    bits >>= 4;
    s_req = x[0];
    sc_core::sc_start(1, sc_core::SC_NS);
    auto y = architecture(x);
    if (s_req_exist.read() != y[0]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (s_gnt_pos.read() != y[1]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (s_gnt.read() != y[2]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (twin_req_exist.read() != s_req_exist.read())
      return 2;
    if (twin_gnt_pos.read() != s_gnt_pos.read())
      return 2;
    if (twin_gnt.read() != s_gnt.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS arb_sp 16 vectors\n";
  return 0;
}
