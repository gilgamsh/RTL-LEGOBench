// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [3:0] req;
wire [0:0] req_exist; reg [0:0] e_req_exist;
wire [2:0] gnt_pos; reg [2:0] e_gnt_pos;
wire [3:0] gnt; reg [3:0] e_gnt;
arb_sp #(.PORT_NUM(4)) dut(.req(req),.req_exist(req_exist),.gnt_pos(gnt_pos),.gnt(gnt));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<16;i=i+1)begin
r=$fscanf(sf,"%h\n",req);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h %h %h\n",e_req_exist,e_gnt_pos,e_gnt);if(r!=3)$fatal(1);
if(req_exist!==e_req_exist)$fatal(1,"arb_sp vector %0d req_exist: %h != %h",i,req_exist,e_req_exist);if(gnt_pos!==e_gnt_pos)$fatal(1,"arb_sp vector %0d gnt_pos: %h != %h",i,gnt_pos,e_gnt_pos);if(gnt!==e_gnt)$fatal(1,"arb_sp vector %0d gnt: %h != %h",i,gnt,e_gnt);
end $display("COSIM PASS arb_sp: 16 vectors");$finish;end endmodule
