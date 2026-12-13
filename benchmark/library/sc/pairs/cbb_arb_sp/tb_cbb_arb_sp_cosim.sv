// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [3:0] req;
wire [3:0] grt; reg [3:0] e_grt;
cbb_arb_sp #(.REQ_NUM(4),.SP_MODE(0)) dut(.req(req),.grt(grt));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<16;i=i+1)begin
r=$fscanf(sf,"%h\n",req);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_grt);if(r!=1)$fatal(1);
if(grt!==e_grt)$fatal(1,"cbb_arb_sp vector %0d grt: %h != %h",i,grt,e_grt);
end $display("COSIM PASS cbb_arb_sp: 16 vectors");$finish;end endmodule
