#pragma once
#include <systemc>
#include <cstdint>
#include "sym_coe_fir_params.h"
namespace cbb_sc::sym_coe_fir {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; int pipe[3]={},p0=0,p1=0,sum=0;unsigned valid=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){for(auto &v:pipe)v=0;p0=p1=sum=0;valid=0;}else{if(valid&2)sum=p0+p1;p0=pipe[0]+pipe[2];p1=2*pipe[1];pipe[2]=pipe[1];pipe[1]=pipe[0];pipe[0]=a&15;if(pipe[0]&8)pipe[0]-=16;valid=((valid<<1)|1)&7;}out=(sum&255)|((uint64_t(valid>>2)&1)<<8); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
