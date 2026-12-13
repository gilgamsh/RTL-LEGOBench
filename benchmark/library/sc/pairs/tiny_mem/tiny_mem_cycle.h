#pragma once
#include <systemc>
#include <cstdint>
#include "tiny_mem_params.h"
namespace cbb_sc::tiny_mem {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t mem[8]={},q=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; bool rd=a&(1ULL<<17);if(!rst.read())q=0;else if(rd)q=mem[(a>>11)&7];out=q|(uint64_t(rst.read()&&rd)<<8);if(clk.event()&&clk.read()&&(a&(1ULL<<16)))mem[(a>>8)&7]=a&255; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
