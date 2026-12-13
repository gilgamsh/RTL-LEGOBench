// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb_sec_only_dec_cosim;
reg [37:0] cd;wire [31:0] od;wire [5:0] s;wire err;reg [31:0] eod;reg [5:0] es;reg eerr,esbe,edbe;
sec_only_dec dut(.cd(cd),.od(od),.s(s),.err(err));
integer fi,fe,n,r,count=0;string stim,expected_path;
string trailing;
initial begin
if(!$value$plusargs("STIM=%s",stim) || !$value$plusargs("EXP=%s",expected_path))$fatal;
fi=$fopen(stim,"r");fe=$fopen(expected_path,"r");if(!fi||!fe)$fatal;
repeat(7040)begin n=$fscanf(fi,"%h\n",cd);if(n!=1)$fatal(1,"malformed or truncated stimulus");begin r=$fscanf(fe,"%h %h %h\n",eod,es,eerr);if(r!=3)$fatal(1,"malformed or truncated expected trace");#1;if({od,s,err} !== {eod,es,eerr})$fatal(1,"decoder mismatch"); count=count+1;end end
if(count!=7040)$fatal; if($fscanf(fi,"%s",trailing)!=-1 || $fscanf(fe,"%s",trailing)!=-1)$fatal(1,"unexpected trailing trace data"); $display("[rtl] sec_only_dec PASS %0d vectors",count);$finish;end
endmodule
