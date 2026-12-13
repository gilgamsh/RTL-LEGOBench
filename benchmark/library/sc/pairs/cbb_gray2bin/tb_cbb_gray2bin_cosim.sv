// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [7:0] gray;
wire [7:0] bin; reg [7:0] e_bin;
cbb_gray2bin #(.BIN_W(8)) dut(.gray(gray),.bin(bin));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<256;i=i+1)begin
r=$fscanf(sf,"%h\n",gray);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_bin);if(r!=1)$fatal(1);
if(bin!==e_bin)$fatal(1,"cbb_gray2bin vector %0d bin: %h != %h",i,bin,e_bin);
end $display("COSIM PASS cbb_gray2bin: 256 vectors");$finish;end endmodule
