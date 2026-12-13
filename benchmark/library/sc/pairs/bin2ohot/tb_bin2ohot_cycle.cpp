// SPDX-License-Identifier: MIT
#include "bin2ohot_arch.h"
#include "bin2ohot_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::bin2ohot;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  sc_core::sc_signal<uint64_t> s_bin;
  dut.bin(s_bin);
  twin.bin(s_bin);
  sc_core::sc_signal<uint64_t> s_ohot;
  dut.ohot(s_ohot);
  sc_core::sc_signal<uint64_t> twin_ohot;
  twin.ohot(twin_ohot);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  for (unsigned i = 0; i < 16; ++i) {
    Input x{};
    uint64_t bits = i;
    x[0] = bits & 15;
    bits >>= 4;
    s_bin = x[0];
    sc_core::sc_start(1, sc_core::SC_NS);
    auto y = architecture(x);
    if (s_ohot.read() != y[0]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (twin_ohot.read() != s_ohot.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS bin2ohot 16 vectors\n";
  return 0;
}
