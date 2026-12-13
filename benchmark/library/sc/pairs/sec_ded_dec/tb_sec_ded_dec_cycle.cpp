// SPDX-License-Identifier: MIT
#include "sec_ded_dec_arch.h"
#include "sec_ded_dec_cycle.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
using namespace sc_core;
using namespace sc_dt;
using namespace cbb_sc::sec_ded_dec;
int sc_main(int,char**) {
 std::ofstream stim("build/stim.txt"), exp("build/sc_out.txt");
 assert(stim && exp); stim<<std::hex;exp<<std::hex;
 Cycle dut("dut");unsigned count=0;std::mt19937 rng(123);
sc_signal<sc_uint<DW+CW>> cd;sc_signal<sc_uint<DW>> od;sc_signal<sc_uint<CW>> s;sc_signal<bool> err,single,twice;
 dut.cd(cd);dut.od(od);dut.s(s);dut.err(err);
dut.sbe(single);dut.dbe(twice);
auto check=[&](std::uint64_t code){cd=code;sc_start(1,SC_NS);auto out=decode(code);
 assert(od.read().to_uint()==out.data && s.read().to_uint()==out.syndrome && err.read()==out.error);
assert(single.read()==out.single && twice.read()==out.twice);
stim<<code<<"\n";exp<<out.data<<" "<<out.syndrome<<" "<<out.error<<" "<<out.single<<" "<<out.twice<<"\n";++count;};
 for(int k=0;k<128;++k){auto data=std::uint32_t(rng());auto code=encode(data);check(code);
 assert(decode(code).data==data && !decode(code).error);
 for(int bit=0;bit<DW+CW;++bit){auto bad=code^(1ULL<<bit);check(bad);assert(decode(bad).data==data && decode(bad).error);}
if(k<8) for(int a=0;a<DW+CW;++a)for(int b=a+1;b<DW+CW;++b){auto bad=code^(1ULL<<a)^(1ULL<<b);check(bad);assert(decode(bad).twice);}
}
 for(int k=0;k<2048;++k)check((std::uint64_t(rng())<<CW|rng())&((1ULL<<(DW+CW))-1));
std::cout<<"[sc] sec_ded_dec M_A/M_P PASS "<<count<<" vectors\n";return 0;}
