// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [3:0] ohot;
wire [1:0] bin; reg [1:0] e_bin;
cbb_ohot2bin #(.OHOT_W(4)) dut(.ohot(ohot),.bin(bin));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<16;i=i+1)begin
r=$fscanf(sf,"%h\n",ohot);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_bin);if(r!=1)$fatal(1);
if(bin!==e_bin)$fatal(1,"cbb_ohot2bin vector %0d bin: %h != %h",i,bin,e_bin);
end $display("COSIM PASS cbb_ohot2bin: 16 vectors");$finish;end endmodule
