// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb; reg sampled_src, sampled_dst;reg clk=0;
reg [0:0] clk_wr;
reg [0:0] clk_rd;
reg [0:0] rst_wr_n;
reg [0:0] rst_rd_n;
reg [0:0] fifo_wen;
reg [0:0] fifo_ren;
reg [1:0] cfg_fifo_afull_th;
reg [1:0] cfg_fifo_aempty_th;
wire [0:0] fifo_full;reg [0:0] e_fifo_full;
wire [0:0] fifo_afull;reg [0:0] e_fifo_afull;
wire [2:0] fifo_wcnt;reg [2:0] e_fifo_wcnt;
wire [0:0] err_fifo_wilf;reg [0:0] e_err_fifo_wilf;
wire [0:0] err_fifo_wof;reg [0:0] e_err_fifo_wof;
wire [0:0] fifo_empty;reg [0:0] e_fifo_empty;
wire [0:0] fifo_aempty;reg [0:0] e_fifo_aempty;
wire [2:0] fifo_rcnt;reg [2:0] e_fifo_rcnt;
wire [0:0] err_fifo_rilf;reg [0:0] e_err_fifo_rilf;
wire [0:0] err_fifo_ruf;reg [0:0] e_err_fifo_ruf;
wire [0:0] mem_wen;reg [0:0] e_mem_wen;
wire [1:0] mem_waddr;reg [1:0] e_mem_waddr;
wire [0:0] mem_ren;reg [0:0] e_mem_ren;
wire [1:0] mem_raddr;reg [1:0] e_mem_raddr;
afifo_ctrl #(.DEPTH(4),.SYNC_NUM_W2R(2),.SYNC_NUM_R2W(2),.GRAY_ADDR_LPL(0)) dut(.clk_wr(clk_wr),.clk_rd(clk_rd),.rst_wr_n(rst_wr_n),.rst_rd_n(rst_rd_n),.fifo_wen(fifo_wen),.fifo_ren(fifo_ren),.cfg_fifo_afull_th(cfg_fifo_afull_th),.cfg_fifo_aempty_th(cfg_fifo_aempty_th),.fifo_full(fifo_full),.fifo_afull(fifo_afull),.fifo_wcnt(fifo_wcnt),.err_fifo_wilf(err_fifo_wilf),.err_fifo_wof(err_fifo_wof),.fifo_empty(fifo_empty),.fifo_aempty(fifo_aempty),.fifo_rcnt(fifo_rcnt),.err_fifo_rilf(err_fifo_rilf),.err_fifo_ruf(err_fifo_ruf),.mem_wen(mem_wen),.mem_waddr(mem_waddr),.mem_ren(mem_ren),.mem_raddr(mem_raddr));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h %h %h\n",sampled_src,sampled_dst,rst_wr_n,rst_rd_n,fifo_wen,fifo_ren,cfg_fifo_afull_th,cfg_fifo_aempty_th);if(r!=8)$fatal(1);#1;clk_wr=sampled_src;clk_rd=sampled_dst;#1;clk=1;#2;r=$fscanf(ef,"%h %h %h %h %h %h %h %h %h %h %h %h %h %h\n",e_fifo_full,e_fifo_afull,e_fifo_wcnt,e_err_fifo_wilf,e_err_fifo_wof,e_fifo_empty,e_fifo_aempty,e_fifo_rcnt,e_err_fifo_rilf,e_err_fifo_ruf,e_mem_wen,e_mem_waddr,e_mem_ren,e_mem_raddr);if(r!=14)$fatal(1);if(fifo_full!==e_fifo_full)$fatal(1,"afifo_ctrl cycle %0d fifo_full %h != %h",i,fifo_full,e_fifo_full);if(fifo_afull!==e_fifo_afull)$fatal(1,"afifo_ctrl cycle %0d fifo_afull %h != %h",i,fifo_afull,e_fifo_afull);if(fifo_wcnt!==e_fifo_wcnt)$fatal(1,"afifo_ctrl cycle %0d fifo_wcnt %h != %h",i,fifo_wcnt,e_fifo_wcnt);if(err_fifo_wilf!==e_err_fifo_wilf)$fatal(1,"afifo_ctrl cycle %0d err_fifo_wilf %h != %h",i,err_fifo_wilf,e_err_fifo_wilf);if(err_fifo_wof!==e_err_fifo_wof)$fatal(1,"afifo_ctrl cycle %0d err_fifo_wof %h != %h",i,err_fifo_wof,e_err_fifo_wof);if(fifo_empty!==e_fifo_empty)$fatal(1,"afifo_ctrl cycle %0d fifo_empty %h != %h",i,fifo_empty,e_fifo_empty);if(fifo_aempty!==e_fifo_aempty)$fatal(1,"afifo_ctrl cycle %0d fifo_aempty %h != %h",i,fifo_aempty,e_fifo_aempty);if(fifo_rcnt!==e_fifo_rcnt)$fatal(1,"afifo_ctrl cycle %0d fifo_rcnt %h != %h",i,fifo_rcnt,e_fifo_rcnt);if(err_fifo_rilf!==e_err_fifo_rilf)$fatal(1,"afifo_ctrl cycle %0d err_fifo_rilf %h != %h",i,err_fifo_rilf,e_err_fifo_rilf);if(err_fifo_ruf!==e_err_fifo_ruf)$fatal(1,"afifo_ctrl cycle %0d err_fifo_ruf %h != %h",i,err_fifo_ruf,e_err_fifo_ruf);if(mem_wen!==e_mem_wen)$fatal(1,"afifo_ctrl cycle %0d mem_wen %h != %h",i,mem_wen,e_mem_wen);if(mem_waddr!==e_mem_waddr)$fatal(1,"afifo_ctrl cycle %0d mem_waddr %h != %h",i,mem_waddr,e_mem_waddr);if(mem_ren!==e_mem_ren)$fatal(1,"afifo_ctrl cycle %0d mem_ren %h != %h",i,mem_ren,e_mem_ren);if(mem_raddr!==e_mem_raddr)$fatal(1,"afifo_ctrl cycle %0d mem_raddr %h != %h",i,mem_raddr,e_mem_raddr);end $display("COSIM PASS afifo_ctrl 512 cycles");$finish;end endmodule
