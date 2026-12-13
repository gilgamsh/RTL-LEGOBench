#pragma once
#include <systemc>
#include <cstdint>
#include "cos_sin_map_params.h"
namespace cbb_sc::cos_sin_map {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned q=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read())q=0;else if(b&1){unsigned oct=(a>>3)&7,low=a&7;static const unsigned flags[]={0,4,6,2,3,7,5,1};q=((oct&1?7-low:low)<<3)|flags[oct];}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
