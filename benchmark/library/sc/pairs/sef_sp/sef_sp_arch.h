// SPDX-License-Identifier: MIT
#pragma once
#include "sef_sp_types.h"
namespace cbb_sc::sef_sp {
// Untimed request scheduling: memory-read completion events have due times,
// writes invalidate outstanding correction candidates, and one correction is pending.
// No RTL pipeline arrays or shared State/M_P transition function are used.
struct Arch {
 struct Read {unsigned address,due;};
 unsigned now=0,last_patrol=0,saved_address=0,saved_data=0;
 std::deque<Read> outstanding;
 std::deque<unsigned> user_responses;
 std::optional<unsigned> patrol;
 bool repair=0;
 Output observe(const Input&i)const{
  Output o;bool user=i.org_wen||i.org_ren;
  o.org_rvld=std::find(user_responses.begin(),user_responses.end(),now)!=user_responses.end();
  o.org_rdat=i.mux_rdat;o.sts_fix_addr=saved_address;
  o.sts_fix_inc=repair&&!user;o.sts_ptrl_inc=patrol.has_value()&&!repair&&!user;
  // Arbitration is user > correction > patrol. Data/status are intentionally ungated.
  o.mux_wdat=i.org_wen?i.org_wdat:saved_data;
  if(i.cfg_mem_ena){
   o.mux_addr=user?i.org_addr:repair?saved_address:patrol?*patrol:i.org_addr;
   if(user){o.mux_wen=i.org_wen;o.mux_ren=i.org_ren;}
   else if(repair)o.mux_wen=1;
   else if(patrol)o.mux_ren=1;
  }
  return o;
 }
 void advance(const Input&i){
  if(!i.rst_n){*this=Arch{};return;}
  auto selected=observe(i);bool user=i.org_wen||i.org_ren,was_repair=repair;
  // Cancellation includes the completion edge; it never cancels user read-valid.
  if(i.org_wen)outstanding.erase(std::remove_if(outstanding.begin(),outstanding.end(),[&](Read r){return r.address==i.org_addr;}),outstanding.end());
  auto completed=std::find_if(outstanding.begin(),outstanding.end(),[&](Read r){return r.due==now;});
  if(repair){if(!user||(i.org_wen&&i.org_addr==saved_address))repair=0;}
  else if(i.cfg_fix_ena&&i.mux_rfix&&completed!=outstanding.end()){repair=1;saved_address=completed->address;saved_data=i.mux_rdat;}
  if(!patrol){if(i.cfg_ptrl_ena&&i.prd_pls){last_patrol=(last_patrol+1)%DEPTH;patrol=last_patrol;}}
  else if((!user&&!was_repair)||(user&&i.org_addr==*patrol))patrol.reset();
  if(selected.mux_ren)outstanding.push_back({selected.mux_addr,now+RDPL_NUM});
  if(i.org_ren)user_responses.push_back(now+RDPL_NUM);
  ++now;
  while(!outstanding.empty()&&outstanding.front().due<now)outstanding.pop_front();
  while(!user_responses.empty()&&user_responses.front()<now)user_responses.pop_front();
 }
};
}
