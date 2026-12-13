// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb_cosim;
reg clk_wr=0,clk_rd=0,rst_n=0,wen=0,ren=0,cfg=0;reg [1:0]ce=0;reg [2:0]wa=0,ra=0;reg [31:0]wd=0;
wire [2:0]v,e,d;wire [31:0]data[0:2];reg ev;reg [31:0]ed[0:2];reg ee[0:2];integer wevent,revent;
tpram_wrap #(.DEPTH(8),.DATA_BW(32),.RDPL_NUM(2),.ECC_MODE("NONE")) dut0(.mem_wen(wen),.mem_ren(ren),.cfg_frc_sbe(cfg),.mem_rvld(v[0]),.alm_ecc_err(e[0]),.alm_ecc_dbe(d[0]),.rst_wr_n(rst_n),.rst_rd_n(rst_n),.clk_wr(clk_wr),.clk_rd(clk_rd),.mem_rdpl_ce(ce),.mem_waddr(wa),.mem_raddr(ra),.mem_wdata(wd),.mem_rdata(data[0]));
tpram_wrap #(.DEPTH(8),.DATA_BW(32),.RDPL_NUM(2),.ECC_MODE("SEC_ONLY")) dut1(.mem_wen(wen),.mem_ren(ren),.cfg_frc_sbe(cfg),.mem_rvld(v[1]),.alm_ecc_err(e[1]),.alm_ecc_dbe(d[1]),.rst_wr_n(rst_n),.rst_rd_n(rst_n),.clk_wr(clk_wr),.clk_rd(clk_rd),.mem_rdpl_ce(ce),.mem_waddr(wa),.mem_raddr(ra),.mem_wdata(wd),.mem_rdata(data[1]));
tpram_wrap #(.DEPTH(8),.DATA_BW(32),.RDPL_NUM(2),.ECC_MODE("SEC_DED")) dut2(.mem_wen(wen),.mem_ren(ren),.cfg_frc_sbe(cfg),.mem_rvld(v[2]),.alm_ecc_err(e[2]),.alm_ecc_dbe(d[2]),.rst_wr_n(rst_n),.rst_rd_n(rst_n),.clk_wr(clk_wr),.clk_rd(clk_rd),.mem_rdpl_ce(ce),.mem_waddr(wa),.mem_raddr(ra),.mem_wdata(wd),.mem_rdata(data[2]));
integer fi,fe,n,r,k,count=0;string sp,ep;
string trailing;
initial begin
if(!$value$plusargs("STIM=%s",sp)||!$value$plusargs("EXP=%s",ep))$fatal;
fi=$fopen(sp,"r");fe=$fopen(ep,"r");if(!fi||!fe)$fatal;
repeat(5000)begin
clk_wr=0;clk_rd=0;
n=$fscanf(fi,"%h %h %h %h %h %h %h %h %h %h\n",rst_n,wevent,revent,wen,ren,ce,wa,ra,wd,cfg);
if(n!=10)$fatal(1,"malformed or truncated stimulus");begin
r=$fscanf(fe,"%h %h %h %h %h %h %h\n",ev,ed[0],ee[0],ed[1],ee[1],ed[2],ee[2]);if(r!=7)$fatal(1,"malformed or truncated expected trace");if(r!=7)$fatal;
#1;clk_wr=wevent;clk_rd=revent;#1;
for(k=0;k<3;k=k+1)begin if(v[k]!==ev)$fatal(1,"valid mismatch step=%0d mode=%0d",count,k);
if(ev && ({data[k],e[k],d[k]} !== {ed[k],ee[k],1'b0}))$fatal(1,"data/ECC mismatch step=%0d mode=%0d",count,k);end
count=count+1;end end
if(count!=5000)$fatal;if($fscanf(fi,"%s",trailing)!=-1 || $fscanf(fe,"%s",trailing)!=-1)$fatal(1,"unexpected trailing trace data"); $display("[rtl] RAM PASS %0d samples all three ECC modes",count);$finish;end
endmodule
