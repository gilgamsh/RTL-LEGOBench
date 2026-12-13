// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [3:0] vld_s;
reg [7:0] pld_s;
reg [7:0] qos_s;
reg [0:0] rdy_m;
wire [3:0] rdy_s;reg [3:0] e_rdy_s;
wire [0:0] vld_m;reg [0:0] e_vld_m;
wire [1:0] pld_m;reg [1:0] e_pld_m;
cbb_arbmux #(.ARB_MODE(0),.REQ_NUM(4),.PLD_W(2),.QOS_W(2)) dut(.clk(clk),.rst_n(rst_n),.vld_s(vld_s),.pld_s(pld_s),.qos_s(qos_s),.rdy_m(rdy_m),.rdy_s(rdy_s),.vld_m(vld_m),.pld_m(pld_m));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h\n",rst_n,vld_s,pld_s,qos_s,rdy_m);if(r!=5)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h %h\n",e_rdy_s,e_vld_m,e_pld_m);if(r!=3)$fatal(1);if(rdy_s!==e_rdy_s)$fatal(1,"cbb_arbmux cycle %0d rdy_s %h != %h",i,rdy_s,e_rdy_s);if(vld_m!==e_vld_m)$fatal(1,"cbb_arbmux cycle %0d vld_m %h != %h",i,vld_m,e_vld_m);if(pld_m!==e_pld_m)$fatal(1,"cbb_arbmux cycle %0d pld_m %h != %h",i,pld_m,e_pld_m);end $display("COSIM PASS cbb_arbmux 512 cycles");$finish;end endmodule
