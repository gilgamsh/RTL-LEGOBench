// SPDX-License-Identifier: MIT
#include "tpram_wrap_arch.h"
#include "tpram_wrap_cycle.h"
#include <cassert>
#include <fstream>
#include <random>
#include <iostream>
using namespace sc_core;using namespace sc_dt;using namespace cbb_sc::tpram_wrap;
int sc_main(int,char**){
 sc_signal<bool>wclk,rclk,wrst,rrst,wen,ren,inject;
 sc_signal<sc_uint<2>> ce;sc_signal<sc_uint<3>>wa,ra;sc_signal<sc_uint<32>>wd;
 sc_signal<bool> valid[3],error[3],double_error[3];sc_signal<sc_uint<32>>data[3];
 Cycle<0> a("none");Cycle<1>b("sec_only");Cycle<2>c("sec_ded");
 auto bind=[&](auto& m,int i){m.wclk(wclk);m.rclk(rclk);m.wrst(wrst);m.rrst(rrst);m.wen(wen);m.ren(ren);m.inject(inject);m.ce(ce);m.wa(wa);m.ra(ra);m.wd(wd);m.valid(valid[i]);m.error(error[i]);m.double_error(double_error[i]);m.data(data[i]);};
 bind(a,0);bind(b,1);bind(c,2);Architecture<0>ma;Architecture<1>mb;Architecture<2>mc;
 std::ofstream stim("build/stim.txt"),exp("build/sc_out.txt");assert(stim&&exp);stim<<std::hex;exp<<std::hex;
 std::mt19937 rng(425);bool force=false;bool v0=false,v1=false;Word stage0[3],stage1[3];unsigned checked=0;
 for(unsigned k=0;k<5000;++k){
  bool reset=k<2||(k>=2000&&k<2002);bool wevent=k<16||k%3!=0,revent=k<16||k%4!=0;
  
  bool write=k>=2&&k<10?true:(k>=16&&(rng()%3==0));bool read=k>=16&&(rng()%2==0);
  unsigned address=k<10?k-2:rng()%8,raddress=rng()%8;
  if(write&&read&&address==raddress)raddress=(raddress+1)%8;
  unsigned clockenable=rng()%4;bool inj=k>=16&&(rng()%13==0);auto value=std::uint32_t(rng());
  wclk=false;rclk=false;wrst=!reset;rrst=!reset;wen=write;ren=read;ce=clockenable;wa=address&7;ra=raddress;wd=value;inject=inj;sc_start(1,SC_NS);
  if(reset){force=false;v0=v1=false;}
  Word fetched[3];if(revent&&read&&(clockenable&1)){fetched[0]=ma.read(raddress);fetched[1]=mb.read(raddress);fetched[2]=mc.read(raddress);}
  if(revent){if(clockenable&2)for(int i=0;i<3;++i)stage1[i]=stage0[i];if(read&&(clockenable&1))for(int i=0;i<3;++i)stage0[i]=fetched[i];}
  if(wevent&&write){ma.write(address,value,force);mb.write(address,value,force);mc.write(address,value,force);}
  if(!reset&&wevent){if(inj)force=true;else if(write)force=false;}
  if(!reset&&revent){bool old=v0;if(clockenable&1)v0=read;v1=(clockenable&2)?old:false;}
  wclk=wevent;rclk=revent;sc_start(1,SC_NS);
  stim<<!reset<<" "<<wevent<<" "<<revent<<" "<<write<<" "<<read<<" "<<clockenable<<" "<<(address&7)<<" "<<raddress<<" "<<value<<" "<<inj<<"\n";
  exp<<v1;
  for(int i=0;i<3;++i){assert(valid[i].read()==v1);if(v1){assert(data[i].read()==stage1[i].data);assert(error[i].read()==stage1[i].error);assert(!double_error[i].read());++checked;}exp<<" "<<stage1[i].data<<" "<<stage1[i].error;}
  exp<<"\n";
 }
 assert(checked>100);std::cout<<"[sc] tpram_wrap PASS 5000 dual-edge samples, "<<checked<<" valid responses in NONE/SEC_ONLY/SEC_DED\n";return 0;
}
