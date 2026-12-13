`timescale 1ns/1ps
module tb;
  parameter integer M=2;
  parameter integer TAPS=2;
  parameter integer COEFF_WIDTH=16;
  parameter integer DATA_WIDTH=16;
  localparam integer ACC_WIDTH=
      DATA_WIDTH+COEFF_WIDTH+(TAPS<=1?0:$clog2(TAPS));
  localparam integer OUTPUT_WIDTH=ACC_WIDTH+(M<=1?0:$clog2(M));
  localparam integer TOTAL_TAPS=M*TAPS;
  logic clk=0,arst_n=0,in_valid=0;
  logic [DATA_WIDTH-1:0] in_sample=0;
  wire in_ready,out_valid;
  wire [OUTPUT_WIDTH-1:0] out_sample;

  longint unsigned expected;

  poly_decimator #(
    .M(M),.TAPS(TAPS),.COEFF_WIDTH(COEFF_WIDTH),.DATA_WIDTH(DATA_WIDTH)
  ) dut(.*);
always #5 clk = ~clk;
  initial begin
    #1 arst_n=1; #1 arst_n=0; #1;
    if ({in_ready,out_valid,out_sample} !== 0) $fatal(1,"reset");
    @(negedge clk); arst_n=1;
    // M=2, TAPS=2: phase coefficients are [1,2] and [3,4].
    // Accept samples 2,5 into empty history: 5*1 + 2*3 = 11.
    wait(in_ready === 1);
    @(negedge clk); in_sample=2; in_valid=1;
    @(negedge clk); in_valid=0;
    wait(in_ready === 1);
    @(negedge clk); in_sample=5; in_valid=1;
    @(negedge clk); in_valid=0;
    wait(out_valid === 1); #1;
    if (out_sample !== 11) $fatal(1,"two-sample decimation");
    $display("poly_decimator_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
