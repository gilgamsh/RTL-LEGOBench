// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [0:0] upd;
reg [3:0] req;
reg [7:0] qos;
wire [3:0] grt;reg [3:0] e_grt;
cbb_arb_wrap #(.REQ_NUM(4),.QOS_W(2),.ARB_MODE(4)) dut(.clk(clk),.rst_n(rst_n),.upd(upd),.req(req),.qos(qos),.grt(grt));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h\n",rst_n,upd,req,qos);if(r!=4)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h\n",e_grt);if(r!=1)$fatal(1);if(grt!==e_grt)$fatal(1,"cbb_arb_wrap cycle %0d grt %h != %h",i,grt,e_grt);end $display("COSIM PASS cbb_arb_wrap 512 cycles");$finish;end endmodule
