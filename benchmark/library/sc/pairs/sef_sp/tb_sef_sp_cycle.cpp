// SPDX-License-Identifier: MIT
#include <fstream>
#include <iostream>
#include "sef_sp_arch.h"
#include "sef_sp_cycle.h"
using namespace cbb_sc::sef_sp;
void compare(const Output&a,const Output&b,unsigned t){
if(a.org_rvld!=b.org_rvld){std::cerr<<"org_rvld mismatch at "<<t<<" arch="<<a.org_rvld<<" cycle="<<b.org_rvld<<"\n";std::abort();}
if(a.org_rdat!=b.org_rdat){std::cerr<<"org_rdat mismatch at "<<t<<" arch="<<a.org_rdat<<" cycle="<<b.org_rdat<<"\n";std::abort();}
if(a.mux_wen!=b.mux_wen){std::cerr<<"mux_wen mismatch at "<<t<<" arch="<<a.mux_wen<<" cycle="<<b.mux_wen<<"\n";std::abort();}
if(a.mux_ren!=b.mux_ren){std::cerr<<"mux_ren mismatch at "<<t<<" arch="<<a.mux_ren<<" cycle="<<b.mux_ren<<"\n";std::abort();}
if(a.mux_addr!=b.mux_addr){std::cerr<<"mux_addr mismatch at "<<t<<" arch="<<a.mux_addr<<" cycle="<<b.mux_addr<<"\n";std::abort();}
if(a.mux_wdat!=b.mux_wdat){std::cerr<<"mux_wdat mismatch at "<<t<<" arch="<<a.mux_wdat<<" cycle="<<b.mux_wdat<<"\n";std::abort();}
if(a.sts_ptrl_inc!=b.sts_ptrl_inc){std::cerr<<"sts_ptrl_inc mismatch at "<<t<<" arch="<<a.sts_ptrl_inc<<" cycle="<<b.sts_ptrl_inc<<"\n";std::abort();}
if(a.sts_fix_inc!=b.sts_fix_inc){std::cerr<<"sts_fix_inc mismatch at "<<t<<" arch="<<a.sts_fix_inc<<" cycle="<<b.sts_fix_inc<<"\n";std::abort();}
if(a.sts_fix_addr!=b.sts_fix_addr){std::cerr<<"sts_fix_addr mismatch at "<<t<<" arch="<<a.sts_fix_addr<<" cycle="<<b.sts_fix_addr<<"\n";std::abort();}
}
void dump(std::ofstream&f,const Output&o){f<<std::hex<<o.org_rvld<<" ";f<<std::hex<<o.org_rdat<<" ";f<<std::hex<<o.mux_wen<<" ";f<<std::hex<<o.mux_ren<<" ";f<<std::hex<<o.mux_addr<<" ";f<<std::hex<<o.mux_wdat<<" ";f<<std::hex<<o.sts_ptrl_inc<<" ";f<<std::hex<<o.sts_fix_inc<<" ";f<<std::hex<<o.sts_fix_addr<<" ";f<<"\n";}
int sc_main(int,char**){
 sc_core::sc_signal<bool> clk,rst;Cycle dut("dut");dut.clk(clk);dut.reset_n(rst);Arch arch;
 std::ofstream stim("build/stim.txt"),exp("build/sc_out.txt");assert(stim&&exp);unsigned cycles=0;
 auto step=[&](Input i){
  dut.input=i;clk=0;rst=i.rst_n;sc_core::sc_start(1,sc_core::SC_NS);if(!i.rst_n)arch=Arch{};
stim<<std::hex<<i.rst_n<<" ";stim<<std::hex<<i.prd_pls<<" ";stim<<std::hex<<i.org_wen<<" ";stim<<std::hex<<i.org_ren<<" ";stim<<std::hex<<i.org_addr<<" ";stim<<std::hex<<i.org_wdat<<" ";stim<<std::hex<<i.mux_rdat<<" ";stim<<std::hex<<i.mux_rfix<<" ";stim<<std::hex<<i.cfg_ptrl_ena<<" ";stim<<std::hex<<i.cfg_fix_ena<<" ";stim<<std::hex<<i.cfg_mem_ena<<" ";stim<<"\n";
  auto before=dut.observe();compare(arch.observe(i),before,cycles);dump(exp,before);
  clk=1;sc_core::sc_start(1,sc_core::SC_NS);arch.advance(i);auto after=dut.observe();compare(arch.observe(i),after,cycles);dump(exp,after);++cycles;return std::make_pair(before,after);
 };
 auto reset=[&](){Input i;i.rst_n=0;step(i);};
 auto repair=[&](){Input i;i.org_ren=1;i.org_addr=3;assert(!step(i).second.org_rvld);i=Input{};assert(step(i).second.org_rvld);i.mux_rfix=1;i.mux_rdat=0xa5;auto o=step(i).second;assert(o.sts_fix_inc&&o.mux_wen&&o.mux_addr==3&&o.mux_wdat==0xa5);};
 reset();repair();
 // Same-address user write discards a pending correction, preserving user data.
 Input i;i.org_wen=1;i.org_addr=3;i.org_wdat=0x7e;
 auto pair=step(i);assert(pair.first.mux_wen&&pair.first.mux_wdat==0x7e&&!pair.first.sts_fix_inc);assert(!pair.second.sts_fix_inc);
 // Cancel the read in either pipeline stage; user-valid remains a two-edge delay.
 for(unsigned cancel=1;cancel<=2;++cancel){reset();i=Input{};i.org_ren=1;i.org_addr=2;step(i);if(cancel==2)step(Input{});i=Input{};i.org_wen=1;i.org_addr=2;i.mux_rfix=1;step(i);i=Input{};i.mux_rfix=1;for(unsigned n=0;n<3;++n)assert(!step(i).second.sts_fix_inc);}
 // Pending user > repair > patrol arbitration, and requests retained through stalls.
 reset();repair();i=Input{};i.org_ren=1;i.org_addr=4;i.prd_pls=1;pair=step(i);assert(pair.first.mux_ren&&pair.first.mux_addr==4&&!pair.first.sts_fix_inc);
 pair=step(Input{});assert(pair.first.sts_fix_inc&&pair.first.mux_addr==3);assert(pair.second.sts_ptrl_inc&&pair.second.mux_addr==1);step(Input{});
 // Patrol starts at 1 and wraps correctly for DEPTH=5 (not power of two).
 reset();for(unsigned n=0;n<12;++n){i=Input{};i.prd_pls=1;auto o=step(i).second;assert(o.sts_ptrl_inc&&o.mux_ren&&o.mux_addr==(n+1)%5);step(Input{});}
 // Memory gate blocks commands, but does not gate status/dequeue or user-valid.
 reset();repair();i=Input{};i.cfg_mem_ena=0;pair=step(i);assert(!pair.first.mux_wen&&!pair.first.mux_ren&&pair.first.mux_addr==0&&pair.first.sts_fix_inc);assert(!pair.second.sts_fix_inc);
 i.org_ren=1;step(i);i.org_ren=0;assert(step(i).second.org_rvld);
 // Fixed-seed traffic exercises stalls, disable/re-enable, overlaps and read-data forwarding.
 uint64_t seed=0x3891ab;auto random=[&](){seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;return seed;};
 for(unsigned n=0;n<1600;++n){i=Input{};i.rst_n=n%277!=0;i.prd_pls=n%11==0;i.org_wen=random()%3==0;i.org_ren=!i.org_wen&&random()%2;i.org_addr=random()%5;i.org_wdat=random()&255;i.mux_rdat=random()&255;i.mux_rfix=random()&1;i.cfg_ptrl_ena=random()%7!=0;i.cfg_fix_ena=random()%5!=0;i.cfg_mem_ena=random()%9!=0;step(i);}
 std::cout<<"PASS: independent M_A event queue / M_P pipeline, directed cancellation/arbitration/gates/wrap and 1600 random cycles; "<<cycles<<" total cycles\n";return 0;
}
