#pragma once
#include <systemc>
#include <cstdint>
#include "ds_sat_tru_params.h"
namespace cbb_sc::ds_sat_tru {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; 
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; uint64_t lane[2]={a,b};for(int j=0;j<2;j++){unsigned v=lane[j]&511,h=v>>7;bool ov=h!=0&&h!=3;out|=uint64_t(ov?((v&256)?64:63):((v>>1)&127))<<(j*7);out|=uint64_t(ov)<<14;} y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
