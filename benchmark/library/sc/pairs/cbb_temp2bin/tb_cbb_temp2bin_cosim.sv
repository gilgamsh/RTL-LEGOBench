// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [6:0] temp;
wire [2:0] bin; reg [2:0] e_bin;
cbb_temp2bin #(.TEMP_W(7)) dut(.temp(temp),.bin(bin));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<128;i=i+1)begin
r=$fscanf(sf,"%h\n",temp);if(r!=1)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_bin);if(r!=1)$fatal(1);
if(bin!==e_bin)$fatal(1,"cbb_temp2bin vector %0d bin: %h != %h",i,bin,e_bin);
end $display("COSIM PASS cbb_temp2bin: 128 vectors");$finish;end endmodule
