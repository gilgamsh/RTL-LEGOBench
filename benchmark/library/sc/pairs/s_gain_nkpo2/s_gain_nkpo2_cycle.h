#pragma once
#include <systemc>
#include <cstdint>
#include "s_gain_nkpo2_params.h"
namespace cbb_sc::s_gain_nkpo2 {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; 
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; unsigned k=b&7;if(k<1)k=1;if(k>5)k=5;unsigned ext=(a&128)?(a|0xff00):a;out=(ext>>k)&127; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
