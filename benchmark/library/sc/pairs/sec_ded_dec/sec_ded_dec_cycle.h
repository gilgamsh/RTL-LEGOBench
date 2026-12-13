// SPDX-License-Identifier: MIT
// Default DW=32 specialization; independent functional and bit-matrix models.
#pragma once
#include <systemc>
#include <array>
#include <cstdint>
#include "sec_ded_dec_params.h"
namespace cbb_sc::sec_ded_dec {
SC_MODULE(Cycle) {
 sc_core::sc_in<sc_dt::sc_uint<DW+CW>> cd{"cd"};
 sc_core::sc_out<sc_dt::sc_uint<DW>> od{"od"};
 sc_core::sc_out<sc_dt::sc_uint<CW>> s{"s"};
 sc_core::sc_out<bool> err{"err"};
 sc_core::sc_out<bool> sbe{"sbe"},dbe{"dbe"};
 void evaluate() { auto code=cd.read().to_uint64(); unsigned syndrome=unsigned(code>>DW);
 for(int i=0;i<CW;++i){auto x=std::uint32_t(code)&rows[i]; bool parity=false; while(x){parity=!parity;x&=x-1;} syndrome^=unsigned(parity)<<i;}
 std::uint32_t mask=0; for(int bit=0;bit<DW;++bit){unsigned column=0;for(int row=0;row<CW;++row) column|=((rows[row]>>bit)&1U)<<row;if(column==syndrome) mask|=std::uint32_t(1)<<bit;}
 od.write(std::uint32_t(code)^mask);s.write(syndrome);err.write(syndrome!=0); bool parity=false;for(auto x=syndrome;x;x&=x-1)parity=!parity;sbe.write(parity);dbe.write(syndrome!=0&&!parity); }
 SC_CTOR(Cycle) { SC_METHOD(evaluate); sensitive << cd; }
};
}
