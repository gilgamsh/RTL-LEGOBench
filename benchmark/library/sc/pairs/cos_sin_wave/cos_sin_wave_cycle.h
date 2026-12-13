#pragma once
#include <systemc>
#include <cstdint>
#include "cos_sin_wave_params.h"
namespace cbb_sc::cos_sin_wave {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned ct[8]={100,99,97,94,91,86,81,74},st[8]={5,15,25,34,43,52,60,67};unsigned addr=0,swap=0,ci=0,si=0,rc=100,rs=0,swap1=0,ci1=0,si1=0,q=100,phase=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){addr=swap=ci=si=swap1=ci1=si1=phase=0;rc=100;rs=0;q=100;}else if(b&1){int cv=swap1?rs:rc,sv=swap1?rc:rs;if(ci1)cv=-cv;if(si1)sv=-sv;q=(cv&255)|(uint64_t(sv&255)<<8);rc=ct[addr];rs=st[addr];swap1=swap;ci1=ci;si1=si;unsigned p=((phase>>2)+((phase>>1)&1))&63,oct=p>>3;addr=(oct&1)?7-(p&7):(p&7);swap=(oct==1||oct==2||oct==5||oct==6);ci=(oct>=2&&oct<=5);si=oct>=4;phase=(phase+a)&255;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
