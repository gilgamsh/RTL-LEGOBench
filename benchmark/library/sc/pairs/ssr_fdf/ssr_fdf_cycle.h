#pragma once
#include <systemc>
#include <cstdint>
#include "ssr_fdf_params.h"
namespace cbb_sc::ssr_fdf {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; bool v0=false,v1=false,pv=false,cv=false,empty=true,e1=true;int buffer=0,p0=0,p1=0,prod0=0,prod1=0,sum=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){v0=v1=pv=cv=false;empty=e1=true;buffer=p0=p1=prod0=prod1=sum=0;}else{cv=pv;if(pv)sum=prod0+prod1;prod0=p0;prod1=2*p1;pv=v1;if(v1){p1=p0;if(e1){p0=a&15;if(p0&8)p0-=16;buffer=(a>>4)&15;if(buffer&8)buffer-=16;}else p0=buffer;}e1=empty;v1=v0;if(v0)empty=!empty;v0=true;}out=(uint64_t(v0)<<6)|(uint64_t(v0&&empty)<<7)|(uint64_t(cv)<<8)|(uint64_t(sum&255)<<9); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
