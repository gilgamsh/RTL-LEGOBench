// SPDX-License-Identifier: MIT
// Default DW=32 specialization; independent functional and bit-matrix models.
#pragma once
#include <systemc>
#include <array>
#include <cstdint>
#include "sec_ded_enc_params.h"
namespace cbb_sc::sec_ded_enc {
SC_MODULE(Cycle) {
 sc_core::sc_in<sc_dt::sc_uint<DW>> od{"od"};
 sc_core::sc_in<bool> frc_sbe{"frc_sbe"};
 sc_core::sc_in<bool> frc_dbe{"frc_dbe"};
 sc_core::sc_out<sc_dt::sc_uint<DW+CW>> cd{"cd"};
 void evaluate() { std::uint64_t data=od.read().to_uint64(), check=0;
 for(int i=0;i<CW;++i) {unsigned x=std::uint32_t(data)&rows[i]; bool parity=false; while(x){parity=!parity;x&=x-1;} check|=std::uint64_t(parity)<<i;}
 cd.write(data | (check<<DW));
cd.write((data|(check<<DW)) ^ (frc_dbe.read()?3ULL:frc_sbe.read()?1ULL:0ULL)); }
 SC_CTOR(Cycle) { SC_METHOD(evaluate); sensitive << od << frc_sbe << frc_dbe; }
};
}
