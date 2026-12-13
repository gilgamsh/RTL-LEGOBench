`timescale 1ns/1ps
module tb;
reg [63:0] x,z; reg clk=0,rst; wire [7:0] y; reg[63:0] expected; localparam integer VECTOR_COUNT=4096; integer s,e,rc,re,i=0; reg [4095:0] extra;reg [4095:0] sp,ep;
lpsg_prbs #(.LPSG_DW(8),.LVL_BW(2),.PRBS_N(7),.EMA_K_MAX(3),.EMA_K_MIN(1),.GAIN_DW(4),.GAIN_FW(1)) dut(.clk(clk),.rst_n(rst),.cke(z[0]),.cfg_ema_k(2'd2),.cfg_gain(4'd4),.lpsg_dat(y));
initial begin
 if(!$value$plusargs("STIM=%s",sp)||!$value$plusargs("EXP=%s",ep)) $fatal(1,"paths");
 s=$fopen(sp,"r");e=$fopen(ep,"r");
 if(s==0 || e==0) $fatal(1,"cannot open stimulus/expected file");
 while(i<VECTOR_COUNT)begin
 clk=0;rc=$fscanf(s,"%h %h %h",x,z,rst);re=$fscanf(e,"%h",expected);
 if(rc!=3 || re!=1) $fatal(1,"malformed or truncated vector %0d: stimulus fields=%0d expected fields=%0d",i,rc,re);
 if((^x===1'bx) || (^z===1'bx) || (^rst===1'bx) || (^expected===1'bx)) $fatal(1,"unknown bits in vector %0d",i);
 begin #5;clk=1;#5;if(y !== expected[7:0])$fatal(1,"lpsg_prbs vector %0d got %h expected %h",i,y,expected);i=i+1;end
 end
 if(i!=VECTOR_COUNT) $fatal(1,"wrong vector count");
 rc=$fscanf(s,"%s",extra);re=$fscanf(e,"%s",extra);
 if(rc>0 || re>0 || !$feof(s) || !$feof(e)) $fatal(1,"extra stimulus or expected data after %0d vectors",i);
 $fclose(s);$fclose(e);
 $display("PASS RTL lpsg_prbs %0d vectors",i);$finish;end
endmodule
