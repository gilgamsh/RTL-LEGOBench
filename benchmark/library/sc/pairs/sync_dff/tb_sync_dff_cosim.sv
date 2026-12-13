// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [7:0] d;
wire [7:0] q;reg [7:0] e_q;
sync_dff #(.INI(0),.SYNC_NUM(3),.BW(8)) dut(.clk(clk),.rst_n(rst_n),.d(d),.q(q));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h\n",rst_n,d);if(r!=2)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h\n",e_q);if(r!=1)$fatal(1);if(q!==e_q)$fatal(1,"sync_dff cycle %0d q %h != %h",i,q,e_q);end $display("COSIM PASS sync_dff 512 cycles");$finish;end endmodule
