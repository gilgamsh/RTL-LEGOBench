// SPDX-License-Identifier: MIT
#include "cbb_binmux_arch.h"
#include "cbb_binmux_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_binmux;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  sc_core::sc_signal<uint64_t> s_sel;
  dut.sel(s_sel);
  twin.sel(s_sel);
  sc_core::sc_signal<uint64_t> s_bus;
  dut.bus(s_bus);
  twin.bus(s_bus);
  sc_core::sc_signal<uint64_t> s_pld;
  dut.pld(s_pld);
  sc_core::sc_signal<uint64_t> twin_pld;
  twin.pld(twin_pld);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  for (unsigned i = 0; i < 512; ++i) {
    Input x{};
    uint64_t bits = i;
    x[0] = bits & 7;
    bits >>= 3;
    s_sel = x[0];
    x[1] = bits & 63;
    bits >>= 6;
    s_bus = x[1];
    sc_core::sc_start(1, sc_core::SC_NS);
    auto y = architecture(x);
    if (s_pld.read() != y[0]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (twin_pld.read() != s_pld.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_binmux 512 vectors\n";
  return 0;
}
