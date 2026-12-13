// SPDX-License-Identifier: MIT
#include "sec_only_gep_arch.h"
#include "sec_only_gep_cycle.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
using namespace sc_core;
using namespace sc_dt;
using namespace cbb_sc::sec_only_gep;
int sc_main(int,char**) {
 std::ofstream stim("build/stim.txt"), exp("build/sc_out.txt");
 assert(stim && exp); stim<<std::hex;exp<<std::hex;
 Cycle dut("dut");unsigned count=0;std::mt19937 rng(123);
sc_signal<sc_biguint<DW*CW>> ep,gm;dut.ep_ary(ep);dut.gm_ary(gm);sc_start(1,SC_NS);
 assert(ep.read()==pattern() && gm.read()==matrix());
 stim<<0<<"\n"; exp<<pattern().to_string(SC_HEX,false)<<" "<<matrix().to_string(SC_HEX,false)<<"\n";++count;
std::cout<<"[sc] sec_only_gep M_A/M_P PASS "<<count<<" vectors\n";return 0;}
