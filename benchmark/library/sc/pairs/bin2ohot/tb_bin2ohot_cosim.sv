// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [3:0] bin;
wire [15:0] ohot; reg [15:0] e_ohot;
bin2ohot #(.BIN_W(4)) dut(.bin(bin),.ohot(ohot));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<16;i=i+1)begin
r=$fscanf(sf,"%h\n",bin);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_ohot);if(r!=1)$fatal(1);
if(ohot!==e_ohot)$fatal(1,"bin2ohot vector %0d ohot: %h != %h",i,ohot,e_ohot);
end $display("COSIM PASS bin2ohot: 16 vectors");$finish;end endmodule
