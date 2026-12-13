// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb; reg sampled_src, sampled_dst;reg clk=0;
reg [0:0] src_clk;
reg [0:0] dst_clk;
reg [0:0] src_rstn;
reg [0:0] dst_rstn;
reg [0:0] src_pulse;
wire [0:0] dst_pulse;reg [0:0] e_dst_pulse;
cbb_cdc_pulse #(.SYNC_STAGE(2)) dut(.src_clk(src_clk),.dst_clk(dst_clk),.src_rstn(src_rstn),.dst_rstn(dst_rstn),.src_pulse(src_pulse),.dst_pulse(dst_pulse));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h\n",sampled_src,sampled_dst,src_rstn,dst_rstn,src_pulse);if(r!=5)$fatal(1);#1;src_clk=sampled_src;dst_clk=sampled_dst;#1;clk=1;#2;r=$fscanf(ef,"%h\n",e_dst_pulse);if(r!=1)$fatal(1);if(dst_pulse!==e_dst_pulse)$fatal(1,"cbb_cdc_pulse cycle %0d dst_pulse %h != %h",i,dst_pulse,e_dst_pulse);end $display("COSIM PASS cbb_cdc_pulse 512 cycles");$finish;end endmodule
