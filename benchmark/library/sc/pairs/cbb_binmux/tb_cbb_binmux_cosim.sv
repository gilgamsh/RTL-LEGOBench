// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg [2:0] sel;
reg [5:0] bus;
wire [1:0] pld; reg [1:0] e_pld;
cbb_binmux #(.NUM(3),.SEL_W(3),.PLD_W(2)) dut(.sel(sel),.bus(bus),.pld(pld));
integer sf,ef,r,i; reg[4095:0] path,hdr; initial begin
if(!$value$plusargs("STIM=%s",path)) $fatal(1); sf=$fopen(path,"r"); if(!$value$plusargs("EXP=%s",path)) $fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);
for(i=0;i<512;i=i+1)begin
r=$fscanf(sf,"%h %h\n",sel,bus);if(r!=2)$fatal(1);#1;
r=$fscanf(ef,"%h\n",e_pld);if(r!=1)$fatal(1);
if(pld!==e_pld)$fatal(1,"cbb_binmux vector %0d pld: %h != %h",i,pld,e_pld);
end $display("COSIM PASS cbb_binmux: 512 vectors");$finish;end endmodule
