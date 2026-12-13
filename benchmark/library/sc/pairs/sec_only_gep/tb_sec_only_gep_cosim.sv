// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb_sec_only_gep_cosim;
wire [191:0] ep_ary,gm_ary;reg [191:0] eep,egm;integer dummy;
sec_only_gep dut(.ep_ary(ep_ary),.gm_ary(gm_ary));
integer fi,fe,n,r,count=0;string stim,expected_path;
string trailing;
initial begin
if(!$value$plusargs("STIM=%s",stim) || !$value$plusargs("EXP=%s",expected_path))$fatal;
fi=$fopen(stim,"r");fe=$fopen(expected_path,"r");if(!fi||!fe)$fatal;
repeat(1)begin n=$fscanf(fi,"%h\n",dummy);if(n!=1)$fatal(1,"malformed or truncated stimulus");begin r=$fscanf(fe,"%h %h\n",eep,egm);if(r!=2)$fatal(1,"malformed or truncated expected trace");#1;if(ep_ary !== eep || gm_ary !== egm)$fatal(1,"matrix mismatch"); count=count+1;end end
if(count!=1)$fatal; if($fscanf(fi,"%s",trailing)!=-1 || $fscanf(fe,"%s",trailing)!=-1)$fatal(1,"unexpected trailing trace data"); $display("[rtl] sec_only_gep PASS %0d vectors",count);$finish;end
endmodule
