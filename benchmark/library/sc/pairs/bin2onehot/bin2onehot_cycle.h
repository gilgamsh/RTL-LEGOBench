#pragma once
#include <systemc>
#include <cstdint>
#include "bin2onehot_params.h"
namespace cbb_sc::bin2onehot {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; for(unsigned j=0;j<8;++j)if(j==(a&7))out|=1ULL<<j; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
