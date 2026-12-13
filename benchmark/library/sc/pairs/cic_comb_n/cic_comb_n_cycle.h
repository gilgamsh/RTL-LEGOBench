#pragma once
#include <systemc>
#include <cstdint>
#include "cic_comb_n_params.h"
namespace cbb_sc::cic_comb_n {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t d0[3]={},d1[3]={},q0=0,q1=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){for(auto &v:d0)v=0;for(auto &v:d1)v=0;q0=q1=0;}else if(b&1){q1=(q0-d1[2])&255;d1[2]=d1[1];d1[1]=d1[0];d1[0]=q0;q0=(a-d0[2])&255;d0[2]=d0[1];d0[1]=d0[0];d0[0]=a;}out=q1; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
