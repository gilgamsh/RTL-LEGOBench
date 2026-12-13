#pragma once
#include <systemc>
#include <cstdint>
#include "pi_nco_params.h"
namespace cbb_sc::pi_nco {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned acc=0,inc=0,prop=0,freq=0,phs=0;bool valid=false;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){acc=inc=prop=freq=phs=0;valid=false;}else if(b&1){phs=(phs+freq)&255;int av=acc,pv=prop;if(av&128)av-=256;if(pv&128)pv-=256;int requested=int((a>>8)&511)+av+pv;freq=requested<0?0:requested>511?511:requested;if(b&4)acc=(b>>8)&255;else if(valid&&!(b&8)){int iv=inc;if(iv&128)iv-=256;int sum=av+iv;unsigned bits=sum&511,h=bits>>7;acc=(h==0||h==3)?bits&255:((bits&256)?128:127);}valid=b&2;if(valid)inc=a&255;prop=a&255;}out=(phs>>2)|(((phs+freq)>>8)<<6)|(uint64_t(acc)<<8); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
