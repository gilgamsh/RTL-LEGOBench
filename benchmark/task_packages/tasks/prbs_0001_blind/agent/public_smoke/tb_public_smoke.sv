`timescale 1ns/1ps
module tb #(
  parameter integer W = 4,
  parameter integer L = 7,
  parameter integer T = 3
);
  logic clk = 1'b0;
  logic normal_rst = 1'b1, normal_bypass = 1'b0, normal_valid = 1'b0;
  logic [W-1:0] normal_din = '0, normal_dout;
  logic normal_vout;
  logic [31:0] normal_count;

  scrambler_descrambler #(
    .WIDTH(W), .POLY_LENGTH(L), .POLY_TAP(T), .CHECK_MODE(1'b0)
  ) normal_dut (
    .clk, .rst(normal_rst), .bypass_scrambling(normal_bypass),
    .data_in(normal_din), .valid_in(normal_valid), .data_out(normal_dout),
    .valid_out(normal_vout), .bit_count(normal_count)
  );

always #5 clk = ~clk;
  initial begin
    repeat(2) @(posedge clk); #1;
    if (normal_vout !== 0 || normal_count !== 0) $fatal(1,"reset");
    @(negedge clk); normal_rst=0; normal_bypass=1; normal_din=4'hA; normal_valid=1;
    @(posedge clk); #1;
    if (normal_vout !== 1 || normal_dout !== 4'hA || normal_count !== 4) $fatal(1,"bypass and count");
    @(negedge clk); normal_valid=0;
    @(posedge clk); #1;
    if (normal_vout !== 0 || normal_count !== 4) $fatal(1,"invalid slot");
    $display("prbs_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
