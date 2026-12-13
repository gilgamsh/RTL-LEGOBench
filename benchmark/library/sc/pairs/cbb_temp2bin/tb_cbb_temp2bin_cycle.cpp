// SPDX-License-Identifier: MIT
#include "cbb_temp2bin_arch.h"
#include "cbb_temp2bin_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::cbb_temp2bin;
int sc_main(int, char **) {
  Cycle dut("dut");
  Cycle twin("twin");
  sc_core::sc_signal<uint64_t> s_temp;
  dut.temp(s_temp);
  twin.temp(s_temp);
  sc_core::sc_signal<uint64_t> s_bin;
  dut.bin(s_bin);
  sc_core::sc_signal<uint64_t> twin_bin;
  twin.bin(twin_bin);
  std::ofstream stim("build/stim.txt"), out("build/sc_out.txt");
  stim << "# vectors\n";
  out << "# outputs\n";
  for (unsigned i = 0; i < 128; ++i) {
    Input x{};
    uint64_t bits = i;
    x[0] = bits & 127;
    bits >>= 7;
    s_temp = x[0];
    sc_core::sc_start(1, sc_core::SC_NS);
    auto y = architecture(x);
    if (s_bin.read() != y[0]) {
      std::cerr << "mismatch " << i << "\n";
      return 1;
    }
    if (twin_bin.read() != s_bin.read())
      return 2;
    for (auto v : x)
      stim << std::hex << v << " ";
    stim << "\n";
    for (auto v : y)
      out << std::hex << v << " ";
    out << "\n";
  }
  std::cout << "PAIR PASS cbb_temp2bin 128 vectors\n";
  return 0;
}
