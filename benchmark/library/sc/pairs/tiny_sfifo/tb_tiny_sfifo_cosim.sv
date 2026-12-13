// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [0:0] fifo_wen;
reg [7:0] fifo_wdata;
reg [0:0] fifo_ren;
reg [1:0] cfg_fifo_afull_th;
reg [1:0] cfg_fifo_aempty_th;
wire [0:0] fifo_full;reg [0:0] e_fifo_full;
wire [0:0] fifo_afull;reg [0:0] e_fifo_afull;
wire [7:0] fifo_rdata;reg [7:0] e_fifo_rdata;
wire [0:0] fifo_empty;reg [0:0] e_fifo_empty;
wire [0:0] fifo_aempty;reg [0:0] e_fifo_aempty;
wire [2:0] fifo_cnt;reg [2:0] e_fifo_cnt;
wire [0:0] prefetch_cnt;reg [0:0] e_prefetch_cnt;
wire [0:0] err_fifo_ilf;reg [0:0] e_err_fifo_ilf;
wire [0:0] err_fifo_wof;reg [0:0] e_err_fifo_wof;
wire [0:0] err_fifo_ruf;reg [0:0] e_err_fifo_ruf;
tiny_sfifo #(.DEPTH(4),.DATA_BW(8),.OUT_REG_EN(1)) dut(.clk(clk),.rst_n(rst_n),.fifo_wen(fifo_wen),.fifo_wdata(fifo_wdata),.fifo_ren(fifo_ren),.cfg_fifo_afull_th(cfg_fifo_afull_th),.cfg_fifo_aempty_th(cfg_fifo_aempty_th),.fifo_full(fifo_full),.fifo_afull(fifo_afull),.fifo_rdata(fifo_rdata),.fifo_empty(fifo_empty),.fifo_aempty(fifo_aempty),.fifo_cnt(fifo_cnt),.prefetch_cnt(prefetch_cnt),.err_fifo_ilf(err_fifo_ilf),.err_fifo_wof(err_fifo_wof),.err_fifo_ruf(err_fifo_ruf));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h %h %h\n",rst_n,fifo_wen,fifo_wdata,fifo_ren,cfg_fifo_afull_th,cfg_fifo_aempty_th);if(r!=6)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h %h %h %h %h %h %h %h %h\n",e_fifo_full,e_fifo_afull,e_fifo_rdata,e_fifo_empty,e_fifo_aempty,e_fifo_cnt,e_prefetch_cnt,e_err_fifo_ilf,e_err_fifo_wof,e_err_fifo_ruf);if(r!=10)$fatal(1);if(fifo_full!==e_fifo_full)$fatal(1,"tiny_sfifo cycle %0d fifo_full %h != %h",i,fifo_full,e_fifo_full);if(fifo_afull!==e_fifo_afull)$fatal(1,"tiny_sfifo cycle %0d fifo_afull %h != %h",i,fifo_afull,e_fifo_afull);if(fifo_rdata!==e_fifo_rdata)$fatal(1,"tiny_sfifo cycle %0d fifo_rdata %h != %h",i,fifo_rdata,e_fifo_rdata);if(fifo_empty!==e_fifo_empty)$fatal(1,"tiny_sfifo cycle %0d fifo_empty %h != %h",i,fifo_empty,e_fifo_empty);if(fifo_aempty!==e_fifo_aempty)$fatal(1,"tiny_sfifo cycle %0d fifo_aempty %h != %h",i,fifo_aempty,e_fifo_aempty);if(fifo_cnt!==e_fifo_cnt)$fatal(1,"tiny_sfifo cycle %0d fifo_cnt %h != %h",i,fifo_cnt,e_fifo_cnt);if(prefetch_cnt!==e_prefetch_cnt)$fatal(1,"tiny_sfifo cycle %0d prefetch_cnt %h != %h",i,prefetch_cnt,e_prefetch_cnt);if(err_fifo_ilf!==e_err_fifo_ilf)$fatal(1,"tiny_sfifo cycle %0d err_fifo_ilf %h != %h",i,err_fifo_ilf,e_err_fifo_ilf);if(err_fifo_wof!==e_err_fifo_wof)$fatal(1,"tiny_sfifo cycle %0d err_fifo_wof %h != %h",i,err_fifo_wof,e_err_fifo_wof);if(err_fifo_ruf!==e_err_fifo_ruf)$fatal(1,"tiny_sfifo cycle %0d err_fifo_ruf %h != %h",i,err_fifo_ruf,e_err_fifo_ruf);end $display("COSIM PASS tiny_sfifo 512 cycles");$finish;end endmodule
