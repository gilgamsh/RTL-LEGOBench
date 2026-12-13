#pragma once
#include <systemc>
#include <cstdint>
#include "pi_ctrl_params.h"
namespace cbb_sc::pi_ctrl {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned acc=0,inc=0,prop=0;bool valid=false;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){acc=inc=prop=0;valid=false;}else if(b&1){if(b&4)acc=(b>>8)&255;else if(valid&&!(b&8)){int av=acc,iv=inc;if(av&128)av-=256;if(iv&128)iv-=256;int sum=av+iv;unsigned bits=sum&511,h=bits>>7;acc=(h==0||h==3)?bits&255:((bits&256)?128:127);}valid=b&2;if(valid)inc=a&255;prop=a&255;}int av=acc,pv=prop;if(av&128)av-=256;if(pv&128)pv-=256;out=((av+pv)&511)|(uint64_t(valid)<<9)|(uint64_t(acc)<<10); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
