// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg clk=0,rst_n=1,trans_req=0,trans_rw=0,scl_in=1,sda_in=1;
reg [6:0] trans_adr=0;
reg [3:0] trans_len=1;
reg [7:0] tx_data=0;
wire trans_ack,trans_fail,tx_rdy,rx_vld,scl_od,sda_od;
wire [3:0] tx_seq,rx_seq;
wire [7:0] rx_data;
i2c_mst #(.CLK_DIV(2),.LEN_BW(4)) dut(.*);
integer stim,exp,rc,row=0;
reg [4095:0] stimpath,exppath;
reg [31:0] ea,ef,et,ets,er,ers,erd,ec,ed;
task check;
begin
 rc=$fscanf(exp,"%h %h %h %h %h %h %h %h %h\n",ea,ef,et,ets,er,ers,erd,ec,ed);
 if(rc!=9)$fatal(1,"bad expected row");
 if(trans_ack!==ea[0]||trans_fail!==ef[0]||tx_rdy!==et[0]||tx_seq!==ets[3:0]||rx_vld!==er[0]||rx_seq!==ers[3:0]||rx_data!==erd[7:0]||scl_od!==ec[0]||sda_od!==ed[0])
 $fatal(1,"I2C mismatch row %0d actual=%h expected=%h",row,{trans_ack,trans_fail,tx_rdy,tx_seq,rx_vld,rx_seq,rx_data,scl_od,sda_od},{ea[0],ef[0],et[0],ets[3:0],er[0],ers[3:0],erd[7:0],ec[0],ed[0]});
end
endtask
initial begin
 if(!$value$plusargs("STIM=%s",stimpath)||!$value$plusargs("EXP=%s",exppath))$fatal;
 stim=$fopen(stimpath,"r");exp=$fopen(exppath,"r");if(!stim||!exp)$fatal;
 #1;rst_n=0;#1;
 while(!$feof(stim))begin
  rc=$fscanf(stim,"%h %h %h %h %h %h %h %h\n",rst_n,trans_req,trans_adr,trans_rw,trans_len,tx_data,scl_in,sda_in);
  if(rc==8)begin #1;check;clk=1;#1;check;clk=0;row=row+1;end
  else if(rc!=-1)$fatal(1,"bad stimulus row");
 end
 if(row<1000)$fatal(1,"short trace");
 $display("PASS: i2c_mst RTL cosim %0d cycles, every output pre/post edge, 0 mismatches",row);$finish;
end
endmodule
