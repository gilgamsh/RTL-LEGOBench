#pragma once
#include <systemc>
#include <cstdint>
#include "gray2bin_params.h"
namespace cbb_sc::gray2bin {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; for(int j=7;j>=0;--j){unsigned parity=0;for(int k=j;k<8;++k)parity^=(a>>k)&1;out|=uint64_t(parity)<<j;} y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
