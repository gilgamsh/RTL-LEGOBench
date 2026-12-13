#pragma once
#include <systemc>
#include <cstdint>
#include "acc_params.h"
namespace cbb_sc::acc {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t q=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read())q=0;else if(b&1){if(b&4)q=(b>>8)&255;else if((b&2)&&!(b&8)){int old=q&255,v=a&255;if(old&128)old-=256;if(v&128)v-=256;int sum=old+v;unsigned bits=sum&511,h=bits>>7;q=(h==0||h==3)?(bits&255):((bits&256)?128:127);}}out=q*257; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
