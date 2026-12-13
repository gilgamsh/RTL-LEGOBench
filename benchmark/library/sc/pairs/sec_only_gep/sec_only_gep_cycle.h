// SPDX-License-Identifier: MIT
// Default DW=32 specialization; independent functional and bit-matrix models.
#pragma once
#include <systemc>
#include <array>
#include <cstdint>
#include "sec_only_gep_params.h"
namespace cbb_sc::sec_only_gep {
SC_MODULE(Cycle) {
 sc_core::sc_out<sc_dt::sc_biguint<DW*CW>> ep_ary{"ep_ary"},gm_ary{"gm_ary"};
 void evaluate() { sc_dt::sc_biguint<DW*CW> ep=0,gm=0;
 for(int row=0;row<CW;++row){gm.range((row+1)*DW-1,row*DW)=rows[row];for(int bit=0;bit<DW;++bit)ep[bit*CW+row]=(rows[row]>>bit)&1U;}
 ep_ary.write(ep);gm_ary.write(gm); }
 SC_CTOR(Cycle) { SC_METHOD(evaluate);  }
};
}
