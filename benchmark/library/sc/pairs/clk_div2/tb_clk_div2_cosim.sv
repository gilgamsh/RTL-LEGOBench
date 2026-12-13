// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk_1x=0;
reg [0:0] rst_n;
wire [0:0] clk_0p5x;reg [0:0] e_clk_0p5x;
clk_div2 dut(.clk_1x(clk_1x),.rst_n(rst_n),.clk_0p5x(clk_0p5x));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk_1x=0;r=$fscanf(sf,"%h\n",rst_n);if(r!=1)$fatal(1);#2;clk_1x=1;#2;r=$fscanf(ef,"%h\n",e_clk_0p5x);if(r!=1)$fatal(1);if(clk_0p5x!==e_clk_0p5x)$fatal(1,"clk_div2 cycle %0d clk_0p5x %h != %h",i,clk_0p5x,e_clk_0p5x);end $display("COSIM PASS clk_div2 512 cycles");$finish;end endmodule
