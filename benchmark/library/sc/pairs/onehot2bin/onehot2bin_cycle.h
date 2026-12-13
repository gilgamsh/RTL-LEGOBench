#pragma once
#include <systemc>
#include <cstdint>
#include "onehot2bin_params.h"
namespace cbb_sc::onehot2bin {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; for(unsigned bit=0;bit<3;++bit)for(unsigned j=0;j<8;++j)if(((a>>j)&1)&&((j>>bit)&1))out|=1ULL<<bit; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
