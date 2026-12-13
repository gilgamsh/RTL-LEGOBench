// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb_sec_ded_enc_cosim;
reg [31:0] od;reg frc_sbe;reg frc_dbe;wire [38:0] cd;reg [38:0] expected;
sec_ded_enc dut(.od(od),.frc_sbe(frc_sbe),.frc_dbe(frc_dbe),.cd(cd));
integer fi,fe,n,r,count=0;string stim,expected_path;
string trailing;
initial begin
if(!$value$plusargs("STIM=%s",stim) || !$value$plusargs("EXP=%s",expected_path))$fatal;
fi=$fopen(stim,"r");fe=$fopen(expected_path,"r");if(!fi||!fe)$fatal;
repeat(4096)begin n=$fscanf(fi,"%h %h %h\n",od,frc_sbe,frc_dbe);if(n!=3)$fatal(1,"malformed or truncated stimulus");begin r=$fscanf(fe,"%h\n",expected);if(r!=1)$fatal(1,"malformed or truncated expected trace"); #1; if(cd !== expected) $fatal(1,"encoder mismatch"); count=count+1;end end
if(count!=4096)$fatal; if($fscanf(fi,"%s",trailing)!=-1 || $fscanf(fe,"%s",trailing)!=-1)$fatal(1,"unexpected trailing trace data"); $display("[rtl] sec_ded_enc PASS %0d vectors",count);$finish;end
endmodule
