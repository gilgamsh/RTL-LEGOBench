// SPDX-License-Identifier: MIT
// Timing model derived from tinycbb sef_sp, Copyright (c) 2024 ZhangYihua.
#pragma once
#include "sef_sp_types.h"
namespace cbb_sc::sef_sp {
struct State {
 std::array<unsigned,2> addresses{};
 std::array<bool,2> memory_read{},user_read{};
 bool fix=0,patrol=0;unsigned fix_address=0,fix_data=0,patrol_address=0;
 Output observe(const Input&i)const{
  bool user=i.org_wen||i.org_ren;
  Output o;o.org_rvld=user_read[1];o.org_rdat=i.mux_rdat;
  o.mux_wen=i.cfg_mem_ena&&(i.org_wen||(fix&&!i.org_ren));
  o.mux_ren=i.cfg_mem_ena&&(i.org_ren||(patrol&&!i.org_wen&&!fix));
  o.mux_addr=!i.cfg_mem_ena?0:!user&&fix?fix_address:!user&&patrol?patrol_address:i.org_addr;
  o.mux_wdat=i.org_wen?i.org_wdat:fix_data;
  o.sts_ptrl_inc=!user&&!fix&&patrol;o.sts_fix_inc=!user&&fix;o.sts_fix_addr=fix_address;return o;
 }
 void advance(const Input&i){
  if(!i.rst_n){*this=State{};return;}
  State n=*this;auto o=observe(i);bool user=i.org_wen||i.org_ren;
  if(o.mux_ren)n.addresses[0]=o.mux_addr;
  if(memory_read[0])n.addresses[1]=addresses[0];
  n.memory_read[0]=o.mux_ren;
  n.memory_read[1]=memory_read[0]&&(!i.org_wen||i.org_addr!=addresses[0]);
  n.user_read[0]=i.org_ren;n.user_read[1]=user_read[0];
  bool survives=memory_read[1]&&(!i.org_wen||i.org_addr!=addresses[1]);
  if(fix&&((i.org_wen&&i.org_addr==fix_address)||!user))n.fix=0;
  else if(!fix&&i.cfg_fix_ena&&i.mux_rfix&&survives){n.fix=1;n.fix_address=addresses[1];n.fix_data=i.mux_rdat;}
  if(!patrol&&i.cfg_ptrl_ena&&i.prd_pls){n.patrol=1;n.patrol_address=patrol_address<4?patrol_address+1:0;}
  else if(patrol&&((!user&&!fix)||(user&&i.org_addr==patrol_address)))n.patrol=0;
  *this=n;
 }
};
SC_MODULE(Cycle){
 sc_core::sc_in<bool> clk,reset_n;Input input;State state;
 Output observe()const{return state.observe(input);}
 void tick(){if(!reset_n.read())state=State{};else state.advance(input);}
 SC_CTOR(Cycle){SC_METHOD(tick);sensitive<<clk.pos()<<reset_n.neg();dont_initialize();}
};
}
