#pragma once
#include <systemc>
#include <cstdint>
#include "s_msum_params.h"
namespace cbb_sc::s_msum {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t mem[8]={},w=0,r=0,acc=0,delay=0,q=0;bool empty=true;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; int v=a&255;if(v&128)v-=256;if(!rst.read()){w=r=acc=delay=q=0;empty=true;}else if(b&1){unsigned next=(acc+v)&2047;q=(next-delay)&2047;if(!empty)delay=mem[r];if(r==7)empty=false;r=(w+7)&7;mem[w]=acc;w=(w+1)&7;acc=next;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
