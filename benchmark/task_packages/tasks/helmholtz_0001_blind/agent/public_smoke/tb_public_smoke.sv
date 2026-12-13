`timescale 1ns/1ps
module tb;
  logic clk = 0, rst = 1, calibrate = 0, mod_enable = 0;
  logic signed [15:0] audio_in = 0;
  logic [15:0] base_freq = 16'd100;
  logic [7:0] q_factor = 8'd64;
  logic [2:0] cal_done_flags;
  logic signed [15:0] audio_out;

  always #5 clk = ~clk;
  helmholtz_top_module dut (.*);

  initial begin
    repeat(2) @(posedge clk); #1;
    if (audio_out !== 0 || cal_done_flags !== 0) $fatal(1,"reset");
    // Zero target calibration is legal and must terminate.
    @(negedge clk); rst=0; calibrate=1; base_freq=0; audio_in=0; mod_enable=0;
    wait(cal_done_flags === 3'b111);
    @(negedge clk); calibrate=0;
    repeat(4) @(posedge clk); #1;
    if (audio_out !== 0) $fatal(1,"zero audio");
    $display("helmholtz_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
