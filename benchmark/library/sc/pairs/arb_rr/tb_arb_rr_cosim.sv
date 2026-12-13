// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [0:0] sch_en;
reg [3:0] req;
wire [3:0] gnt;reg [3:0] e_gnt;
wire [0:0] req_exist;reg [0:0] e_req_exist;
wire [3:0] gnt_hld;reg [3:0] e_gnt_hld;
arb_rr #(.PORT_NUM(4)) dut(.clk(clk),.rst_n(rst_n),.sch_en(sch_en),.req(req),.gnt(gnt),.req_exist(req_exist),.gnt_hld(gnt_hld));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h\n",rst_n,sch_en,req);if(r!=3)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h %h\n",e_gnt,e_req_exist,e_gnt_hld);if(r!=3)$fatal(1);if(gnt!==e_gnt)$fatal(1,"arb_rr cycle %0d gnt %h != %h",i,gnt,e_gnt);if(req_exist!==e_req_exist)$fatal(1,"arb_rr cycle %0d req_exist %h != %h",i,req_exist,e_req_exist);if(gnt_hld!==e_gnt_hld)$fatal(1,"arb_rr cycle %0d gnt_hld %h != %h",i,gnt_hld,e_gnt_hld);end $display("COSIM PASS arb_rr 512 cycles");$finish;end endmodule
