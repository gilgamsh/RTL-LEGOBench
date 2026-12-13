// SPDX-License-Identifier: MIT
// Timing model derived from tinycbb i2c_mst, Copyright (c) 2024 ZhangYihua.
#pragma once
#include <systemc>
#include "i2c_mst_params.h"
namespace cbb_sc::i2c_mst {
struct Input {unsigned rst_n=0,req=0,adr=0,rw=0,len=1,tx=0,scl=1,sda=1;};
struct Output {unsigned ack,fail,tx_rdy,tx_seq,rx_vld,rx_seq,rx_data,scl_od,sda_od;};
// M_P keeps the divider, sampled SCL, nine-bit shift register and bus FSM.
// All decisions use pre-edge state, matching simultaneous register updates.
struct State {
 enum Phase {Idle,Start,Low,High,StopLow,StopHigh,AlignLow};
 unsigned divider=0,phase=Idle,bit=0,remaining=0,shift=0x100,seq=0;
 bool sampled_scl=1,address=0,done=0,ack=0,fail=0,scl_od=1,sda_od=1;
 unsigned next(const Input&i) const {
  switch(phase){
   case Idle:return i.req&&!ack&&i.scl&&i.sda?Start:Idle;
   case Start:return i.scl?Low:StopLow;
   case Low:return done?(i.sda?AlignLow:StopLow):High;
   case High:return sampled_scl?Low:High;
   case StopLow:return sampled_scl?StopHigh:StopLow;
   case StopHigh:return i.sda?Idle:AlignLow;
   default:return StopLow;
  }
 }
 Output observe(const Input&i) const {
  bool byte_done=phase==High&&sampled_scl&&bit>=8;
  bool last=!address&&remaining==1;
  return {unsigned(ack),unsigned(fail),unsigned(!i.rw&&byte_done&&divider==1&&!last),seq,
          unsigned(i.rw&&byte_done&&divider==1&&!address),seq,shift&255,unsigned(scl_od),unsigned(sda_od)};
 }
 void advance(const Input&i){
  if(!i.rst_n){*this=State{};return;}
  State n=*this;
  bool full=divider==1,half=divider==0,high=phase==High&&sampled_scl;
  bool byte_done=high&&bit>=8,last=!address&&remaining==1;
  n.divider=divider^1;
  if(half)n.sampled_scl=i.scl;
  unsigned following=next(i);
  n.ack=phase==StopHigh&&following==Idle&&full&&i.req;
  if(full){
   n.phase=following;
   if(phase==Idle)n.bit=0;else if(high)n.bit=bit>=8?0:bit+1;
   if(phase==Start){n.address=1;n.remaining=i.len;}
   else if(byte_done){n.address=0;if(!address)n.remaining=(remaining-1)&15;}
   n.done=byte_done&&last;
   if(phase==Start)n.shift=(i.adr<<2)|(i.rw<<1)|1;
   else if(phase==StopHigh||phase==Idle)n.shift=0x100;
   else if(byte_done){
    bool nack=(address&&remaining==1)||(!address&&remaining==2);
    n.shift=last?0:!i.rw?((i.tx<<1)|1):(0x1fe|unsigned(nack));
   }else if(high)n.shift=((shift<<1)&511)|unsigned(!address&&i.rw&&i.sda);
   n.scl_od=following!=Low&&following!=AlignLow;
   if(phase==Start)n.fail=!i.scl;
   else if(byte_done&&(address||!i.rw)&&i.sda)n.fail=1;
   auto o=observe(i);
   if(phase==Idle)n.seq=0;else if(o.tx_rdy||o.rx_vld)n.seq=(seq+1)&15;
  }
  if(half){
   if(phase==Idle||phase==StopHigh)n.sda_od=1;
   else if(phase==Start||phase==StopLow||phase==AlignLow||done)n.sda_od=0;
   else n.sda_od=(shift>>8)&1;
  }
  *this=n;
 }
};
SC_MODULE(Cycle){
 sc_core::sc_in<bool> clk,reset_n;Input input;State state;
 void tick(){if(!reset_n.read())state=State{};else state.advance(input);}
 Output observe()const{return state.observe(input);}
 SC_CTOR(Cycle){SC_METHOD(tick);sensitive<<clk.pos()<<reset_n.neg();dont_initialize();}
};
}
