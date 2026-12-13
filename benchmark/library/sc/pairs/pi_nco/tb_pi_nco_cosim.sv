`timescale 1ns/1ps
module tb;
reg [63:0] x,z; reg clk=0,rst; wire [15:0] y; reg[63:0] expected; localparam integer VECTOR_COUNT=1024; integer s,e,rc,re,i=0; reg [4095:0] extra;reg [4095:0] sp,ep;
pi_nco #(.IN_DW(8),.IN_FW(7),.PHS_FW(6),.NCO_FW(8),.FREQ_DW(9),.PINC_DW(8),.IINC_DW(8),.IACC_FW(8),.KP_MAX(2),.KP_MIN(1),.KI_MAX(2),.KI_MIN(1)) dut(.clk(clk),.rst_n(rst),.cke(z[0]),.in_vld(z[1]),.in_err(x[7:0]),.out_phs(y[5:0]),.out_over_1p(y[7:6]),.cfg_kp(2'd1),.cfg_ki(2'd1),.cfg_freq_word(x[16:8]),.cfg_ofst_clr(z[2]),.cfg_ofst_frz(z[3]),.cfg_ofst_ini(z[15:8]),.sts_ofst_rtv(y[15:8]));
initial begin
 if(!$value$plusargs("STIM=%s",sp)||!$value$plusargs("EXP=%s",ep)) $fatal(1,"paths");
 s=$fopen(sp,"r");e=$fopen(ep,"r");
 if(s==0 || e==0) $fatal(1,"cannot open stimulus/expected file");
 while(i<VECTOR_COUNT)begin
 clk=0;rc=$fscanf(s,"%h %h %h",x,z,rst);re=$fscanf(e,"%h",expected);
 if(rc!=3 || re!=1) $fatal(1,"malformed or truncated vector %0d: stimulus fields=%0d expected fields=%0d",i,rc,re);
 if((^x===1'bx) || (^z===1'bx) || (^rst===1'bx) || (^expected===1'bx)) $fatal(1,"unknown bits in vector %0d",i);
 begin #5;clk=1;#5;if(y !== expected[15:0])$fatal(1,"pi_nco vector %0d got %h expected %h",i,y,expected);i=i+1;end
 end
 if(i!=VECTOR_COUNT) $fatal(1,"wrong vector count");
 rc=$fscanf(s,"%s",extra);re=$fscanf(e,"%s",extra);
 if(rc>0 || re>0 || !$feof(s) || !$feof(e)) $fatal(1,"extra stimulus or expected data after %0d vectors",i);
 $fclose(s);$fclose(e);
 $display("PASS RTL pi_nco %0d vectors",i);$finish;end
endmodule
