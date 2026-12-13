#pragma once
#include <systemc>
#include <cstdint>
#include "sum_of_prdct_params.h"
namespace cbb_sc::sum_of_prdct {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; int prod[3]={},sum=0;bool v=false;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; bool ovld=v;if(!rst.read()){for(auto &p:prod)p=0;sum=0;v=ovld=false;}else{if(v)sum=prod[0]+prod[1]+prod[2];for(int j=0;j<3;j++){int c=(b>>(j*4))&15,d=(a>>(j*4))&15;if(c&8)c-=16;if(d&8)d-=16;prod[j]=c*d;}v=(b>>16)&1;}unsigned bits=sum&1023,h=bits>>7;bool ov=h!=0&&h!=7;out=(ov?((bits&512)?128:127):(bits&255))|(uint64_t(ovld)<<8)|(uint64_t(ov)<<9); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
