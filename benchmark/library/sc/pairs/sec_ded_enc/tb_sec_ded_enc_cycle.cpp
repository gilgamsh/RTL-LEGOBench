// SPDX-License-Identifier: MIT
#include "sec_ded_enc_arch.h"
#include "sec_ded_enc_cycle.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
using namespace sc_core;
using namespace sc_dt;
using namespace cbb_sc::sec_ded_enc;
int sc_main(int,char**) {
 std::ofstream stim("build/stim.txt"), exp("build/sc_out.txt");
 assert(stim && exp); stim<<std::hex;exp<<std::hex;
 Cycle dut("dut");unsigned count=0;std::mt19937 rng(123);
sc_signal<sc_uint<DW>> od; sc_signal<sc_uint<DW+CW>> cd;sc_signal<bool> single,twice;
 dut.od(od);dut.cd(cd);dut.frc_sbe(single);
dut.frc_dbe(twice);
for(int k=0;k<4096;++k){auto data=std::uint32_t(rng());bool se=k&1,de=k&2;
 od=data;single=se;twice=de;sc_start(1,SC_NS);
 auto expected=encode(data)^((de?3ULL:se?1ULL:0ULL));
 assert(cd.read().to_uint64()==expected);stim<<data<<" "<<se<<" "<<de<<"\n";exp<<expected<<"\n";++count;
}
std::cout<<"[sc] sec_ded_enc M_A/M_P PASS "<<count<<" vectors\n";return 0;}
