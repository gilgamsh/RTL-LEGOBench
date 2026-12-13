// SPDX-License-Identifier: MIT
// Default DW=32 specialization; independent functional and bit-matrix models.
#pragma once
#include <systemc>
#include <array>
#include <cstdint>
#include "sec_only_gep_params.h"
namespace cbb_sc::sec_only_gep {
inline std::uint64_t encode(std::uint32_t data) {
 unsigned check=0;
 for(unsigned bit=0;bit<DW;++bit) if((data>>bit)&1U) check ^= columns[bit];
 return data | (std::uint64_t(check)<<DW);
}
struct Decoded {std::uint32_t data; unsigned syndrome; bool error, single, twice;};
inline Decoded decode(std::uint64_t code) {
 unsigned syndrome=unsigned((encode(std::uint32_t(code)) ^ code)>>DW);
 std::uint32_t data=std::uint32_t(code);
 for(unsigned bit=0;bit<DW;++bit) if(syndrome==columns[bit]) data ^= std::uint32_t(1)<<bit;
 bool odd=false; for(unsigned s=syndrome;s;s>>=1) odd ^= bool(s&1);
 return {data,syndrome,syndrome!=0,odd,syndrome!=0 && !odd};
}
inline sc_dt::sc_biguint<DW*CW> pattern() {
 sc_dt::sc_biguint<DW*CW> out=0;
 for(int i=0;i<DW;++i) out.range((i+1)*CW-1,i*CW)=columns[i];
 return out;
}
inline sc_dt::sc_biguint<DW*CW> matrix() {
 sc_dt::sc_biguint<DW*CW> out=0;
 for(int i=0;i<DW;++i) for(int j=0;j<CW;++j) out[j*DW+i]=(columns[i]>>j)&1;
 return out;
}
}
