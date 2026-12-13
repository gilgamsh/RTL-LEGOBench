#include "complex_mul_arch.h"
#include "complex_mul_cycle.h"
#include <fstream>
#include <iostream>
using namespace cbb_sc::complex_mul;
int sc_main(int,char**) {
 sc_core::sc_signal<sc_dt::sc_uint<64>> x,z,y; sc_core::sc_signal<bool> clk,rst;
 Arch oracle, independent;
 Model m("m");m.x(x);m.z(z);m.y(y);m.clk(clk);m.rst(rst);
 std::ofstream s("build/stim.txt"),e("build/sc_out.txt");
 for(U i=0;i<4096;++i) {U a=(i*7919)&65535,b=(i*2654435761ULL)^0xa59635c871fa120bULL; bool r=i%101!=0;
 clk=false;rst=r;x=a;z=b;sc_core::sc_start(5,sc_core::SC_NS);
 clk=true;sc_core::sc_start(5,sc_core::SC_NS);
 U expected=oracle.step(a,b,!r);
 if(independent.step(a,b,!r)!=expected){std::cerr<<"Arch instances interfere\n";return 1;}
 if(y.read().to_uint64()!=expected){std::cerr<<"mismatch "<<i<<" got "<<y.read()<<" expected "<<expected<<"\n";return 1;}
 s<<std::hex<<a<<" "<<b<<" "<<r<<"\n";e<<std::hex<<expected<<"\n";
 }std::cout<<"PASS M_A/M_P complex_mul 4096 vectors\n";return 0;
}
