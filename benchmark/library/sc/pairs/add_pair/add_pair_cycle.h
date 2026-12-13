#pragma once
#include <systemc>
#include <cstdint>
#include "add_pair_params.h"
namespace cbb_sc::add_pair {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; 
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; out=((a&255)+((a>>8)&255))|(((a>>16)&255)<<9)|(((b>>1)&1)<<18); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
