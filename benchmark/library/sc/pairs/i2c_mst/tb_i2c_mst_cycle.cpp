// SPDX-License-Identifier: MIT
#include <fstream>
#include <iostream>
#include "i2c_mst_arch.h"
#include "i2c_mst_cycle.h"
using namespace cbb_sc::i2c_mst;
void dump(std::ofstream&f,const Output&o){f<<std::hex<<o.ack<<' '<<o.fail<<' '<<o.tx_rdy<<' '<<o.tx_seq<<' '<<o.rx_vld<<' '<<o.rx_seq<<' '<<o.rx_data<<' '<<o.scl_od<<' '<<o.sda_od<<'\n';}
int sc_main(int,char**){
 sc_core::sc_signal<bool> clk,rst;Cycle dut("dut");dut.clk(clk);dut.reset_n(rst);
 std::ofstream stim("build/stim.txt"),exp("build/sc_out.txt");assert(stim&&exp);
 unsigned cycles=0;
 auto step=[&](Input i){
  dut.input=i;clk=0;rst=i.rst_n;sc_core::sc_start(1,sc_core::SC_NS);
  stim<<std::hex<<i.rst_n<<' '<<i.req<<' '<<i.adr<<' '<<i.rw<<' '<<i.len<<' '<<i.tx<<' '<<i.scl<<' '<<i.sda<<'\n';
  Output before=dut.observe();dump(exp,before);clk=1;sc_core::sc_start(1,sc_core::SC_NS);dump(exp,dut.observe());++cycles;return before;
 };
 step(Input{});step(Input{});
 // Lengths 1, 2, 3 and maximum 15; address/data NAK; read last-byte NAK;
 // normal repeated requests and stretched SCL, without resetting between transactions.
 std::vector<Transaction> cases={
  {0x47,0,1,-1,0},{0x47,0,3,-1,1},{0x2a,1,1,-1,0},{0x2a,1,3,-1,1},
  {0x55,0,2,0,0},{0x55,0,3,2,1},{0x35,1,2,0,1},
  {0x7f,0,15,-1,1},{0x01,1,15,-1,1}};
 unsigned stretched=0;
 for(auto plan:cases){
  Arch oracle(plan);Input i;i.rst_n=1;i.adr=plan.adr;i.rw=plan.rw;i.len=plan.len;
  bool slave=1,previous_od=1,finished=0;unsigned hold=0,rises=0,tx_count=0,rx_count=0;
  for(unsigned t=0;t<6000&&!finished;++t){
   i.req=1;
   auto pins=dut.observe();
   if(pins.scl_od&&!previous_od){++rises;if(plan.stretch&&rises%7==2){hold=5;++stretched;}}
   previous_od=pins.scl_od;
   i.scl=pins.scl_od&&!hold;if(hold)--hold;
   if(!i.scl)slave=oracle.slave_release();
   i.sda=pins.sda_od&&slave;
   oracle.bus(i.scl,i.sda);
   i.tx=write_byte(pins.tx_seq);
   auto before=step(i);
   if(before.tx_rdy){assert(!plan.rw);assert(before.tx_seq==tx_count);++tx_count;}
   if(before.rx_vld){assert(plan.rw);assert(before.rx_seq==rx_count);assert(before.rx_data==read_byte(rx_count));++rx_count;}
   if(before.ack){
    oracle.completed();assert(before.fail==unsigned(plan.nack_byte>=0));
    assert(tx_count==(plan.rw?0:plan.len));assert(rx_count==(plan.rw?plan.len:0));finished=1;
   }
  }
  assert(finished);
  i.req=0;i.scl=i.sda=1;
  for(unsigned t=0;t<8;++t){auto o=step(i);assert(!o.ack);}
 }
 assert(stretched>0);
 std::cout<<"PASS: 9 independent M_A transactions (read/write, NAK, sequences, length 15), "<<stretched<<" clock stretches; "<<cycles<<" M_P cycles\n";
 return 0;
}
