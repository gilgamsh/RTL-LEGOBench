#pragma once
#include <systemc>
#include <cstdint>
#include "crc_calc_params.h"
namespace cbb_sc::crc_calc {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; out=b&65535;for(int j=0;j<8;j++){bool fb=((a>>j)^out)&1;out=(out>>1)^(fb?0x8408:0);} y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<x<<z;}
};
}
