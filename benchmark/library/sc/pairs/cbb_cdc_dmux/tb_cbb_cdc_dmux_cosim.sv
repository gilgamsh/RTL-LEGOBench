// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb; reg sampled_src, sampled_dst;reg clk=0;
reg [0:0] src_clk;
reg [0:0] dst_clk;
reg [0:0] src_rstn;
reg [0:0] dst_rstn;
reg [0:0] src_vld;
reg [7:0] src_data;
wire [0:0] dst_vld;reg [0:0] e_dst_vld;
wire [7:0] dst_data;reg [7:0] e_dst_data;
cbb_cdc_dmux #(.SYNC_STAGE(2),.DATA_W(8),.RST_VAL(0)) dut(.src_clk(src_clk),.dst_clk(dst_clk),.src_rstn(src_rstn),.dst_rstn(dst_rstn),.src_vld(src_vld),.src_data(src_data),.dst_vld(dst_vld),.dst_data(dst_data));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h\n",sampled_src,sampled_dst,src_rstn,dst_rstn,src_vld,src_data);if(r!=6)$fatal(1);#1;src_clk=sampled_src;dst_clk=sampled_dst;#1;clk=1;#2;r=$fscanf(ef,"%h %h\n",e_dst_vld,e_dst_data);if(r!=2)$fatal(1);if(dst_vld!==e_dst_vld)$fatal(1,"cbb_cdc_dmux cycle %0d dst_vld %h != %h",i,dst_vld,e_dst_vld);if(dst_data!==e_dst_data)$fatal(1,"cbb_cdc_dmux cycle %0d dst_data %h != %h",i,dst_data,e_dst_data);end $display("COSIM PASS cbb_cdc_dmux 512 cycles");$finish;end endmodule
