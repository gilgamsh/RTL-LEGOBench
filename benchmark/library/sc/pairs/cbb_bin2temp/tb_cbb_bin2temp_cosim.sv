// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [2:0] bin;
wire [6:0] temp; reg [6:0] e_temp;
cbb_bin2temp #(.BIN_W(3)) dut(.bin(bin),.temp(temp));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<8;i=i+1)begin
r=$fscanf(sf,"%h\n",bin);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_temp);if(r!=1)$fatal(1);
if(temp!==e_temp)$fatal(1,"cbb_bin2temp vector %0d temp: %h != %h",i,temp,e_temp);
end $display("COSIM PASS cbb_bin2temp: 8 vectors");$finish;end endmodule
