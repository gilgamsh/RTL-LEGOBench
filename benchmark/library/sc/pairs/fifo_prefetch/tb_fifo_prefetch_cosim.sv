// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [0:0] raw_fifo_empty;
reg [0:0] zrl_fifo_ren;
reg [7:0] mem_rdata;
wire [0:0] raw_fifo_ren;reg [0:0] e_raw_fifo_ren;
wire [0:0] zrl_fifo_empty;reg [0:0] e_zrl_fifo_empty;
wire [7:0] zrl_fifo_rdata;reg [7:0] e_zrl_fifo_rdata;
wire [0:0] zrl_fifo_ruf;reg [0:0] e_zrl_fifo_ruf;
wire [1:0] mem_rdpl_ce;reg [1:0] e_mem_rdpl_ce;
wire [1:0] prefetch_cnt;reg [1:0] e_prefetch_cnt;
fifo_prefetch #(.DATA_BW(8),.RDPL_NUM(2)) dut(.clk(clk),.rst_n(rst_n),.raw_fifo_empty(raw_fifo_empty),.zrl_fifo_ren(zrl_fifo_ren),.mem_rdata(mem_rdata),.raw_fifo_ren(raw_fifo_ren),.zrl_fifo_empty(zrl_fifo_empty),.zrl_fifo_rdata(zrl_fifo_rdata),.zrl_fifo_ruf(zrl_fifo_ruf),.mem_rdpl_ce(mem_rdpl_ce),.prefetch_cnt(prefetch_cnt));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h\n",rst_n,raw_fifo_empty,zrl_fifo_ren,mem_rdata);if(r!=4)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h %h %h %h %h\n",e_raw_fifo_ren,e_zrl_fifo_empty,e_zrl_fifo_rdata,e_zrl_fifo_ruf,e_mem_rdpl_ce,e_prefetch_cnt);if(r!=6)$fatal(1);if(raw_fifo_ren!==e_raw_fifo_ren)$fatal(1,"fifo_prefetch cycle %0d raw_fifo_ren %h != %h",i,raw_fifo_ren,e_raw_fifo_ren);if(zrl_fifo_empty!==e_zrl_fifo_empty)$fatal(1,"fifo_prefetch cycle %0d zrl_fifo_empty %h != %h",i,zrl_fifo_empty,e_zrl_fifo_empty);if(zrl_fifo_rdata!==e_zrl_fifo_rdata)$fatal(1,"fifo_prefetch cycle %0d zrl_fifo_rdata %h != %h",i,zrl_fifo_rdata,e_zrl_fifo_rdata);if(zrl_fifo_ruf!==e_zrl_fifo_ruf)$fatal(1,"fifo_prefetch cycle %0d zrl_fifo_ruf %h != %h",i,zrl_fifo_ruf,e_zrl_fifo_ruf);if(mem_rdpl_ce!==e_mem_rdpl_ce)$fatal(1,"fifo_prefetch cycle %0d mem_rdpl_ce %h != %h",i,mem_rdpl_ce,e_mem_rdpl_ce);if(prefetch_cnt!==e_prefetch_cnt)$fatal(1,"fifo_prefetch cycle %0d prefetch_cnt %h != %h",i,prefetch_cnt,e_prefetch_cnt);end $display("COSIM PASS fifo_prefetch 512 cycles");$finish;end endmodule
