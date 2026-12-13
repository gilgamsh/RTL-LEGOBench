`timescale 1ns/1ps
module tb;
  logic clk = 0;
  logic rst_n = 1;
  logic [3:0] noise_index = 0;
  logic signed [15:0] noise_scale = 0;
  logic signed [15:0] data_in_real = 0;
  logic signed [15:0] data_in_imag = 0;
  logic signed [15:0] data_out_real;
  logic signed [15:0] data_out_imag;

  equalizer_top dut (.*);
always #5 clk = ~clk;
  initial begin
    #1 rst_n=0; #1;
    if (data_out_real !== 0 || data_out_imag !== 0) $fatal(1,"reset");
    // With zero signal and zero noise, the complex FIR output stays zero.
    @(negedge clk); rst_n=1; noise_index=0; noise_scale=0; data_in_real=0; data_in_imag=0;
    repeat(8) begin @(posedge clk); #1;
      if (data_out_real !== 0 || data_out_imag !== 0) $fatal(1,"zero input response");
    end
    $display("dynamic_equalizer_0008 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
