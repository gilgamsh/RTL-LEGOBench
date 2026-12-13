#pragma once
#include <systemc>
#include <cstdint>
#include "mul_add_cscd_wrap_params.h"
namespace cbb_sc::mul_add_cscd_wrap {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; int data=0,product=0;unsigned q=0;bool v0=false,v1=false;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){data=product=q=0;v0=v1=false;}else{if(v1)q=(product+((a>>12)&4095))&4095;int c=a&15,d=(a>>4)&15,d2=(a>>8)&15;if(c&8)c-=16;if(d&8)d-=16;if(d2&8)d2-=16;product=c*data;data=d+d2;v1=v0;v0=b&1;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
