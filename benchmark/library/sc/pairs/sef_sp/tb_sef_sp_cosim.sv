// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;
reg clk=0;
reg [0:0] rst_n=0;
reg [0:0] prd_pls=0;
reg [0:0] org_wen=0;
reg [0:0] org_ren=0;
reg [2:0] org_addr=0;
reg [7:0] org_wdat=0;
reg [7:0] mux_rdat=0;
reg [0:0] mux_rfix=0;
reg [0:0] cfg_ptrl_ena=0;
reg [0:0] cfg_fix_ena=0;
reg [0:0] cfg_mem_ena=0;
wire [0:0] org_rvld;
reg [31:0] e_org_rvld;
wire [7:0] org_rdat;
reg [31:0] e_org_rdat;
wire [0:0] mux_wen;
reg [31:0] e_mux_wen;
wire [0:0] mux_ren;
reg [31:0] e_mux_ren;
wire [2:0] mux_addr;
reg [31:0] e_mux_addr;
wire [7:0] mux_wdat;
reg [31:0] e_mux_wdat;
wire [0:0] sts_ptrl_inc;
reg [31:0] e_sts_ptrl_inc;
wire [0:0] sts_fix_inc;
reg [31:0] e_sts_fix_inc;
wire [2:0] sts_fix_addr;
reg [31:0] e_sts_fix_addr;
sef_sp #(.DEPTH(5),.DATA_BW(8),.RDPL_NUM(2)) dut(.*);
integer stim,exp,rc,row=0;reg [4095:0] sp,ep;
task check;begin
rc=$fscanf(exp,"%h %h %h %h %h %h %h %h %h\n",e_org_rvld,e_org_rdat,e_mux_wen,e_mux_ren,e_mux_addr,e_mux_wdat,e_sts_ptrl_inc,e_sts_fix_inc,e_sts_fix_addr);if(rc!=9)$fatal(1,"bad expected row");
if(org_rvld!==e_org_rvld[0:0])$fatal(1,"org_rvld row %0d got %h expected %h",row,org_rvld,e_org_rvld);
if(org_rdat!==e_org_rdat[7:0])$fatal(1,"org_rdat row %0d got %h expected %h",row,org_rdat,e_org_rdat);
if(mux_wen!==e_mux_wen[0:0])$fatal(1,"mux_wen row %0d got %h expected %h",row,mux_wen,e_mux_wen);
if(mux_ren!==e_mux_ren[0:0])$fatal(1,"mux_ren row %0d got %h expected %h",row,mux_ren,e_mux_ren);
if(mux_addr!==e_mux_addr[2:0])$fatal(1,"mux_addr row %0d got %h expected %h",row,mux_addr,e_mux_addr);
if(mux_wdat!==e_mux_wdat[7:0])$fatal(1,"mux_wdat row %0d got %h expected %h",row,mux_wdat,e_mux_wdat);
if(sts_ptrl_inc!==e_sts_ptrl_inc[0:0])$fatal(1,"sts_ptrl_inc row %0d got %h expected %h",row,sts_ptrl_inc,e_sts_ptrl_inc);
if(sts_fix_inc!==e_sts_fix_inc[0:0])$fatal(1,"sts_fix_inc row %0d got %h expected %h",row,sts_fix_inc,e_sts_fix_inc);
if(sts_fix_addr!==e_sts_fix_addr[2:0])$fatal(1,"sts_fix_addr row %0d got %h expected %h",row,sts_fix_addr,e_sts_fix_addr);
end endtask
initial begin
if(!$value$plusargs("STIM=%s",sp)||!$value$plusargs("EXP=%s",ep))$fatal;stim=$fopen(sp,"r");exp=$fopen(ep,"r");if(!stim||!exp)$fatal;rst_n=1;#1;rst_n=0;#1;
while(!$feof(stim))begin rc=$fscanf(stim,"%h %h %h %h %h %h %h %h %h %h %h\n",rst_n,prd_pls,org_wen,org_ren,org_addr,org_wdat,mux_rdat,mux_rfix,cfg_ptrl_ena,cfg_fix_ena,cfg_mem_ena);if(rc==11)begin #1;check;clk=1;#1;check;clk=0;row=row+1;end else if(rc!=-1)$fatal(1,"bad stimulus");end
if(row<1600)$fatal(1,"short trace");$display("PASS: sef_sp RTL cosim %0d cycles, all outputs pre/post, 0 mismatches",row);$finish;end
endmodule
