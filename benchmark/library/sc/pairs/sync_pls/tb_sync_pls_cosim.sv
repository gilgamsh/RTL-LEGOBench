// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb; reg sampled_src, sampled_dst;reg clk=0;
reg [0:0] clk_src;
reg [0:0] clk_dst;
reg [0:0] rst_src_n;
reg [0:0] rst_dst_n;
reg [0:0] src_pls;
reg [0:0] dst_rdy;
wire [0:0] src_rdy;reg [0:0] e_src_rdy;
wire [0:0] dst_pls;reg [0:0] e_dst_pls;
sync_pls #(.SYNC_NUM_D2S(2),.SYNC_NUM_S2D(2),.CNT_BW(0)) dut(.clk_src(clk_src),.clk_dst(clk_dst),.rst_src_n(rst_src_n),.rst_dst_n(rst_dst_n),.src_pls(src_pls),.dst_rdy(dst_rdy),.src_rdy(src_rdy),.dst_pls(dst_pls));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h\n",sampled_src,sampled_dst,rst_src_n,rst_dst_n,src_pls,dst_rdy);if(r!=6)$fatal(1);#1;clk_src=sampled_src;clk_dst=sampled_dst;#1;clk=1;#2;r=$fscanf(ef,"%h %h\n",e_src_rdy,e_dst_pls);if(r!=2)$fatal(1);if(src_rdy!==e_src_rdy)$fatal(1,"sync_pls cycle %0d src_rdy %h != %h",i,src_rdy,e_src_rdy);if(dst_pls!==e_dst_pls)$fatal(1,"sync_pls cycle %0d dst_pls %h != %h",i,dst_pls,e_dst_pls);end $display("COSIM PASS sync_pls 512 cycles");$finish;end endmodule
