`timescale 1ns/1ps
module tb;
reg [63:0] x,z; reg clk=0,rst; wire [18:0] y; reg[63:0] expected; localparam integer VECTOR_COUNT=1024; integer s,e,rc,re,i=0; reg [4095:0] extra;reg [4095:0] sp,ep;
add_pair #(.OPRD_BW(8),.OPRD_NUM(3),.OPRD_SIGNED(0),.OPRD_REG(0)) dut(.clk(clk),.rst_n(rst),.cke(z[0]),.vld_in(z[1]),.oprds(x[23:0]),.sums(y[17:0]),.vld_out(y[18]));
initial begin
 if(!$value$plusargs("STIM=%s",sp)||!$value$plusargs("EXP=%s",ep)) $fatal(1,"paths");
 s=$fopen(sp,"r");e=$fopen(ep,"r");
 if(s==0 || e==0) $fatal(1,"cannot open stimulus/expected file");
 while(i<VECTOR_COUNT)begin
 clk=0;rc=$fscanf(s,"%h %h %h",x,z,rst);re=$fscanf(e,"%h",expected);
 if(rc!=3 || re!=1) $fatal(1,"malformed or truncated vector %0d: stimulus fields=%0d expected fields=%0d",i,rc,re);
 if((^x===1'bx) || (^z===1'bx) || (^rst===1'bx) || (^expected===1'bx)) $fatal(1,"unknown bits in vector %0d",i);
 begin #5;clk=1;#5;if(y !== expected[18:0])$fatal(1,"add_pair vector %0d got %h expected %h",i,y,expected);i=i+1;end
 end
 if(i!=VECTOR_COUNT) $fatal(1,"wrong vector count");
 rc=$fscanf(s,"%s",extra);re=$fscanf(e,"%s",extra);
 if(rc>0 || re>0 || !$feof(s) || !$feof(e)) $fatal(1,"extra stimulus or expected data after %0d vectors",i);
 $fclose(s);$fclose(e);
 $display("PASS RTL add_pair %0d vectors",i);$finish;end
endmodule
