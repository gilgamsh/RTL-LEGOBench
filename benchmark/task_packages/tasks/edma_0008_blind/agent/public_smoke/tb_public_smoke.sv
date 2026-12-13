`timescale 1ns/1ps
module tb;
  parameter AW=32; parameter PW=3*AW+8;
  logic vdd=1,vss=0,clk=0,nreset=0,irq,access_in=0,wait_out,access_out,wait_in=0,reg_access_in=0,reg_wait_out,reg_access_out,reg_wait_in=0;
  logic [PW-1:0] packet_in=0,packet_out,reg_packet_in=0,reg_packet_out;
  
  edma #(.AW(AW),.PW(PW)) dut(.*);
always #5 clk = ~clk;
  initial begin
    #1 nreset=1; #1 nreset=0; #1;
    if ({irq,access_out,reg_access_out} !== 0) $fatal(1,"reset");
    @(negedge clk); nreset=1;
    // A single EMESH write passes through while DMA is idle.
    packet_in={32'd4,32'd6,32'd8,8'h05}; access_in=1;
    @(posedge clk); #1;
    if (access_out !== 1 || packet_out !== packet_in) $fatal(1,"slave packet pass-through");
    $display("edma_0008 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
