// SPDX-License-Identifier: MIT
#pragma once
#include <cassert>
#include <vector>
#include "i2c_mst_params.h"
namespace cbb_sc::i2c_mst {
inline unsigned write_byte(unsigned n){return (0x35+n*0x27)&255;}
inline unsigned read_byte(unsigned n){return (0xa6^(n*0x39))&255;}
// M_A is a transaction oracle and wire decoder, with no divider or master FSM.
// It specifies address/payload order and ninth-bit ACK/NAK independently of M_P.
struct Transaction {
 unsigned adr,rw,len;int nack_byte;bool stretch;
 std::vector<unsigned> bytes()const{
  std::vector<unsigned> b{(adr<<1)|rw};
  for(unsigned n=0;n<len;++n)b.push_back(rw?read_byte(n):write_byte(n));
  return b;
 }
};
struct Arch {
 Transaction plan;std::vector<unsigned> expected;
 unsigned byte_index=0,bit_index=0,assembled=0,starts=0,stops=0;
 bool active=0,last_scl=1,last_sda=1;
 explicit Arch(Transaction p):plan(p),expected(p.bytes()){assert(p.len>=1&&p.len<=15);}
 // Slave changes SDA only while SCL is low, using decoded bus position.
 bool slave_release()const{
  if(!active)return true;
  if(bit_index==8){
   if(byte_index==0||!plan.rw)return int(byte_index)==plan.nack_byte;
   return true; // master supplies ACK/NAK for read payload
  }
  if(plan.rw&&byte_index>0&&byte_index<expected.size())
   return (expected[byte_index]>>(7-bit_index))&1;
  return true;
 }
 void bus(bool scl,bool sda){
  if(scl&&last_scl&&last_sda&&!sda){assert(!active);active=1;++starts;byte_index=bit_index=assembled=0;}
  else if(scl&&last_scl&&!last_sda&&sda){
   assert(active);assert(byte_index==expected.size());assert(bit_index<=1&&assembled==0);active=0;++stops;
  }else if(active&&!last_scl&&scl){
   if(bit_index<8){assembled=(assembled<<1)|unsigned(sda);++bit_index;}
   else{
    assert(byte_index<expected.size());assert(assembled==expected[byte_index]);
    bool nack=(byte_index==0||!plan.rw)?int(byte_index)==plan.nack_byte:byte_index==plan.len;
    assert(sda==nack);++byte_index;bit_index=assembled=0;
   }
  }
  last_scl=scl;last_sda=sda;
 }
 void completed()const{assert(starts==1&&stops==1&&!active);assert(byte_index==expected.size());}
};
}
