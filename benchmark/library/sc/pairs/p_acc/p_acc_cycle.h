#pragma once
#include <systemc>
#include <cstdint>
#include "p_acc_params.h"
namespace cbb_sc::p_acc {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned acc=0,inc=0;bool valid=false;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){acc=inc=0;valid=false;}else if(b&1){if(b&4)acc=((b>>8)&255)<<1;else if(valid&&!(b&8)){int av=acc&511,iv=inc&255;if(av&256)av-=512;if(iv&128)iv-=256;int sum=av+iv;acc=(sum>255?255:(sum< -256?256:sum&511));}valid=b&2;if(valid)inc=a&255;}out=((acc>>1)&255)*257; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
