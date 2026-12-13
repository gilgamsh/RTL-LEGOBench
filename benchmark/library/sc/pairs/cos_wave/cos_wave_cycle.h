#pragma once
#include <systemc>
#include <cstdint>
#include "cos_wave_params.h"
namespace cbb_sc::cos_wave {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned ct[16]={100,99,97,94,91,86,81,74,67,60,52,43,34,25,15,5};unsigned phase=0,addr=0,ci=0,ci1=0,rc=100,q=100;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){phase=addr=ci=ci1=0;rc=q=100;}else if(b&1){q=(ci1?-int(rc):int(rc))&255;rc=ct[addr];ci1=ci;unsigned p=((phase>>2)+((phase>>1)&1))&63,quad=p>>4;addr=(quad&1)?15-(p&15):(p&15);ci=(quad==1||quad==2);phase=(phase+a)&255;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
