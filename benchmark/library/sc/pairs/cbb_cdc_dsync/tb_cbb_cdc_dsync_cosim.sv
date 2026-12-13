// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [7:0] sync_in;
wire [7:0] sync_out;reg [7:0] e_sync_out;
cbb_cdc_dsync #(.SYNC_STAGE(2),.DATA_W(8),.RST_VAL(0)) dut(.clk(clk),.rst_n(rst_n),.sync_in(sync_in),.sync_out(sync_out));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h\n",rst_n,sync_in);if(r!=2)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h\n",e_sync_out);if(r!=1)$fatal(1);if(sync_out!==e_sync_out)$fatal(1,"cbb_cdc_dsync cycle %0d sync_out %h != %h",i,sync_out,e_sync_out);end $display("COSIM PASS cbb_cdc_dsync 512 cycles");$finish;end endmodule
