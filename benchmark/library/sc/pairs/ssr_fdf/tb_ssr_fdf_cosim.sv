`timescale 1ns/1ps
module tb;
reg [63:0] x,z; reg clk=0,rst; wire [16:0] y; reg[63:0] expected; localparam integer VECTOR_COUNT=1024; integer s,e,rc,re,i=0; reg [4095:0] extra;reg [4095:0] sp,ep;
ssr_fdf #(.PHS_FW(6),.NCO_FW(8),.RDPL(1),.CDW(4),.CFW(0),.IDW(4),.IFW(0),.ODW(8),.OFW(0),.COE_NUM(2),.IN_REG_EN(0),.CSCD_LEN_MAX(4),.LVL_REG(0)) dut(.clk(clk),.rst_n(rst),.ref_vld(1'b1),.freq_word(9'd256),.coe_ram_radr(y[5:0]),.coe_ram_ren(y[6]),.coe_ram_rdat(8'h21),.smp_fifo_ren(y[7]),.smp_fifo_rdat(x[7:0]),.out_vld(y[8]),.out_dat(y[16:9]));
initial begin
 if(!$value$plusargs("STIM=%s",sp)||!$value$plusargs("EXP=%s",ep)) $fatal(1,"paths");
 s=$fopen(sp,"r");e=$fopen(ep,"r");
 if(s==0 || e==0) $fatal(1,"cannot open stimulus/expected file");
 while(i<VECTOR_COUNT)begin
 clk=0;rc=$fscanf(s,"%h %h %h",x,z,rst);re=$fscanf(e,"%h",expected);
 if(rc!=3 || re!=1) $fatal(1,"malformed or truncated vector %0d: stimulus fields=%0d expected fields=%0d",i,rc,re);
 if((^x===1'bx) || (^z===1'bx) || (^rst===1'bx) || (^expected===1'bx)) $fatal(1,"unknown bits in vector %0d",i);
 begin #5;clk=1;#5;if(y !== expected[16:0])$fatal(1,"ssr_fdf vector %0d got %h expected %h",i,y,expected);i=i+1;end
 end
 if(i!=VECTOR_COUNT) $fatal(1,"wrong vector count");
 rc=$fscanf(s,"%s",extra);re=$fscanf(e,"%s",extra);
 if(rc>0 || re>0 || !$feof(s) || !$feof(e)) $fatal(1,"extra stimulus or expected data after %0d vectors",i);
 $fclose(s);$fclose(e);
 $display("PASS RTL ssr_fdf %0d vectors",i);$finish;end
endmodule
