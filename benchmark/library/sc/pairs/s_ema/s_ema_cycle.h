#pragma once
#include <systemc>
#include <cstdint>
#include "s_ema_params.h"
namespace cbb_sc::s_ema {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t q=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read())q=0;else if(b&1){if(b&4)q=((b>>8)&255)<<2;else if(b&2){int cur=a&255,avg=(q>>2)&255;if(cur&128)cur-=256;if(avg&128)avg-=256;q=(q+cur-avg)&2047;}}out=(q>>2)&255; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
