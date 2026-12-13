// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_cfg_n;
reg [0:0] cs;
reg [0:0] re;
reg [0:0] we;
reg [7:0] wd;
reg [0:0] bwe;
reg [7:0] bwd;
wire [7:0] q;reg [7:0] e_q;
wire [0:0] fwe;reg [0:0] e_fwe;
wire [0:0] fre;reg [0:0] e_fre;
bid_rw_reg #(.DW(8),.INI(90)) dut(.clk(clk),.rst_cfg_n(rst_cfg_n),.cs(cs),.re(re),.we(we),.wd(wd),.bwe(bwe),.bwd(bwd),.q(q),.fwe(fwe),.fre(fre));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h %h\n",rst_cfg_n,cs,re,we,wd,bwe,bwd);if(r!=7)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h %h\n",e_q,e_fwe,e_fre);if(r!=3)$fatal(1);if(q!==e_q)$fatal(1,"bid_rw_reg cycle %0d q %h != %h",i,q,e_q);if(fwe!==e_fwe)$fatal(1,"bid_rw_reg cycle %0d fwe %h != %h",i,fwe,e_fwe);if(fre!==e_fre)$fatal(1,"bid_rw_reg cycle %0d fre %h != %h",i,fre,e_fre);end $display("COSIM PASS bid_rw_reg 512 cycles");$finish;end endmodule
