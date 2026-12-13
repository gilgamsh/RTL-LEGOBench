// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb; reg sampled_src, sampled_dst;reg clk=0;
reg [0:0] clk_src;
reg [0:0] clk_dst;
reg [0:0] rst_src_n;
reg [0:0] rst_dst_n;
reg [0:0] src_req;
reg [7:0] src_info;
reg [0:0] src_nfr;
reg [0:0] dst_ack;
reg [7:0] dst_resp;
wire [0:0] src_ack;reg [0:0] e_src_ack;
wire [7:0] src_resp;reg [7:0] e_src_resp;
wire [0:0] dst_req;reg [0:0] e_dst_req;
wire [7:0] dst_info;reg [7:0] e_dst_info;
wire [0:0] dst_nfr;reg [0:0] e_dst_nfr;
sync_req #(.INFO_BW(8),.RESP_BW(8),.INFO_INPUT_HOLD(1),.RESP_INPUT_HOLD(1),.SYNC_NUM_D2S(2),.SYNC_NUM_S2D(2)) dut(.clk_src(clk_src),.clk_dst(clk_dst),.rst_src_n(rst_src_n),.rst_dst_n(rst_dst_n),.src_req(src_req),.src_info(src_info),.src_nfr(src_nfr),.dst_ack(dst_ack),.dst_resp(dst_resp),.src_ack(src_ack),.src_resp(src_resp),.dst_req(dst_req),.dst_info(dst_info),.dst_nfr(dst_nfr));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h %h %h %h\n",sampled_src,sampled_dst,rst_src_n,rst_dst_n,src_req,src_info,src_nfr,dst_ack,dst_resp);if(r!=9)$fatal(1);#1;clk_src=sampled_src;clk_dst=sampled_dst;#1;clk=1;#2;r=$fscanf(ef,"%h %h %h %h %h\n",e_src_ack,e_src_resp,e_dst_req,e_dst_info,e_dst_nfr);if(r!=5)$fatal(1);if(src_ack!==e_src_ack)$fatal(1,"sync_req cycle %0d src_ack %h != %h",i,src_ack,e_src_ack);if(src_resp!==e_src_resp)$fatal(1,"sync_req cycle %0d src_resp %h != %h",i,src_resp,e_src_resp);if(dst_req!==e_dst_req)$fatal(1,"sync_req cycle %0d dst_req %h != %h",i,dst_req,e_dst_req);if(dst_info!==e_dst_info)$fatal(1,"sync_req cycle %0d dst_info %h != %h",i,dst_info,e_dst_info);if(dst_nfr!==e_dst_nfr)$fatal(1,"sync_req cycle %0d dst_nfr %h != %h",i,dst_nfr,e_dst_nfr);end $display("COSIM PASS sync_req 512 cycles");$finish;end endmodule
