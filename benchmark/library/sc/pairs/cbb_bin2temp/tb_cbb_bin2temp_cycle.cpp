// SPDX-License-Identifier: MIT
#include "cbb_bin2temp_arch.h"
#include "cbb_bin2temp_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_bin2temp;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  sc_core::sc_signal<uint64_t> s_bin;
  dut.bin(s_bin);
  twin.bin(s_bin);
  sc_core::sc_signal<uint64_t> s_temp;
  dut.temp(s_temp);
  sc_core::sc_signal<uint64_t> twin_temp;
  twin.temp(twin_temp);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  for (unsigned i = 0; i < 8; ++i) {
    Input x{};
    uint64_t bits = i;
    x[0] = bits & 7;
    bits >>= 3;
    s_bin = x[0];
    sc_core::sc_start(1, sc_core::SC_NS);
    auto y = architecture(x);
    if (s_temp.read() != y[0]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (twin_temp.read() != s_temp.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_bin2temp 8 vectors\n";
  return 0;
}
