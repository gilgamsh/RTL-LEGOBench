// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb; reg sampled_src, sampled_dst;reg clk=0;
reg [0:0] clk_src;
reg [0:0] clk_dst;
reg [0:0] rst_src_n;
reg [0:0] rst_dst_n;
reg [0:0] src_vld;
reg [0:0] dst_rdy;
reg [7:0] src_data;
wire [0:0] src_rdy;reg [0:0] e_src_rdy;
wire [0:0] dst_vld;reg [0:0] e_dst_vld;
wire [7:0] dst_data;reg [7:0] e_dst_data;
sync_bus #(.SYNC_NUM_D2S(2),.SYNC_NUM_S2D(2),.DATA_BW(8)) dut(.clk_src(clk_src),.clk_dst(clk_dst),.rst_src_n(rst_src_n),.rst_dst_n(rst_dst_n),.src_vld(src_vld),.dst_rdy(dst_rdy),.src_data(src_data),.src_rdy(src_rdy),.dst_vld(dst_vld),.dst_data(dst_data));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h %h\n",sampled_src,sampled_dst,rst_src_n,rst_dst_n,src_vld,dst_rdy,src_data);if(r!=7)$fatal(1);#1;clk_src=sampled_src;clk_dst=sampled_dst;#1;clk=1;#2;r=$fscanf(ef,"%h %h %h\n",e_src_rdy,e_dst_vld,e_dst_data);if(r!=3)$fatal(1);if(src_rdy!==e_src_rdy)$fatal(1,"sync_bus cycle %0d src_rdy %h != %h",i,src_rdy,e_src_rdy);if(dst_vld!==e_dst_vld)$fatal(1,"sync_bus cycle %0d dst_vld %h != %h",i,dst_vld,e_dst_vld);if(dst_data!==e_dst_data)$fatal(1,"sync_bus cycle %0d dst_data %h != %h",i,dst_data,e_dst_data);end $display("COSIM PASS sync_bus 512 cycles");$finish;end endmodule
