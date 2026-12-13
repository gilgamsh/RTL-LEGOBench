// SPDX-License-Identifier: MIT
#pragma once
#include <systemc>
#include "spram_wrap_params.h"
namespace cbb_sc::spram_wrap {
template<int Mode> struct Cycle:sc_core::sc_module {
 sc_core::sc_in<bool> wclk{"wclk"},rclk{"rclk"},wrst{"wrst"},rrst{"rrst"};
 sc_core::sc_in<bool> wen{"wen"},ren{"ren"},inject{"inject"};
 sc_core::sc_in<sc_dt::sc_uint<2>> ce{"ce"};
 sc_core::sc_in<sc_dt::sc_uint<3>> wa{"wa"},ra{"ra"};
 sc_core::sc_in<sc_dt::sc_uint<32>> wd{"wd"};
 sc_core::sc_out<bool> valid{"valid"},error{"error"},double_error{"double_error"};
 sc_core::sc_out<sc_dt::sc_uint<32>> data{"data"};
 std::array<std::uint64_t,DEPTH> mem{};
 std::uint64_t q0=0,q1=0;bool v0=false,v1=false,force=false;
 static std::uint64_t encode(std::uint32_t d) {
  if constexpr(Mode==0)return d;
  unsigned c=0;for(unsigned i=0;i<(Mode==1?6:7);++i){auto x=d&(Mode==1?only_rows[i]:ded_rows[i]);bool parity=false;for(;x;x&=x-1)parity=!parity;c|=unsigned(parity)<<i;}
  return d | (std::uint64_t(c)<<32);
 }
 static unsigned syndrome(std::uint64_t d) {return unsigned((encode(std::uint32_t(d))^d)>>32);}
 static std::uint32_t decode(std::uint64_t d) {
  unsigned s=syndrome(d);std::uint32_t mask=0;
  if constexpr(Mode!=0)for(unsigned b=0;b<32;++b){unsigned col=0;for(unsigned i=0;i<(Mode==1?6:7);++i)col|=(((Mode==1?only_rows[i]:ded_rows[i])>>b)&1U)<<i;if(col==s)mask|=1U<<b;}
  return std::uint32_t(d)^mask;
 }
 void step() {
  bool read_edge=rclk.event()&&rclk.read(),write_edge=wclk.event()&&wclk.read();
  // Snapshot reads before writes when edges coincide (colliding addresses excluded).
  if(read_edge){if(ce.read()[1])q1=q0;if(ren.read()&&ce.read()[0])q0=mem[ra.read().to_uint()];}
  if(!rrst.read()){v0=v1=false;}
  else if(read_edge){bool old=v0;if(ce.read()[0])v0=ren.read();v1=ce.read()[1]?old:false;}
  if(write_edge&&wen.read())mem[wa.read().to_uint()]=encode(wd.read().to_uint())^((Mode!=0&&force)?1ULL:0ULL);
  if(!wrst.read())force=false;
  else if(write_edge){if(inject.read())force=true;else if(wen.read())force=false;}
  data.write(decode(q1));valid.write(v1);unsigned s=Mode==0?0:syndrome(q1);error.write(s!=0);
  bool odd=false;for(auto x=s;x;x&=x-1)odd=!odd;double_error.write(Mode==2 && s!=0 && !odd);
 }
 SC_HAS_PROCESS(Cycle);
 explicit Cycle(sc_core::sc_module_name n):sc_module(n){SC_METHOD(step);sensitive<<wclk.pos()<<rclk.pos()<<wrst.neg()<<rrst.neg();}
};
}
