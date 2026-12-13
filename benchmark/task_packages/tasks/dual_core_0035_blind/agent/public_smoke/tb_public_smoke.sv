`timescale 1ns/1ps
module tb;
  logic clk_48=0,rst_n=0,rx_j=1,rx_se0=0;
  logic tx_en,tx_j,tx_se0,data_in_valid=0;
  logic [7:0] data_in=0;
  logic [1:0] handshake=2'b01;
  logic [6:0] usb_address=7'd5;
  logic [3:0] endpoint;
  logic direction_in,setup,data_toggle=0;
  logic [7:0] data_out;
  logic usb_rst,transaction_active,data_strobe,success;

  usb dut(.*);
always #5 clk_48 = ~clk_48;
  initial begin
    #1 rst_n=1; #1 rst_n=0; #1;
    if ({tx_en,transaction_active,success,endpoint,usb_rst} !== 0) $fatal(1,"reset");
    @(negedge clk_48); rst_n=1; rx_j=1; rx_se0=0;
    repeat(8) @(posedge clk_48); #1;
    if (tx_en !== 0 || transaction_active !== 0) $fatal(1,"idle J");
    // At 48 MHz, 2.5 us of SE0 is 120 clocks; allow synchronizer latency.
    @(negedge clk_48); rx_j=0; rx_se0=1;
    repeat(132) @(posedge clk_48); #1;
    if (usb_rst !== 1) $fatal(1,"USB bus reset");
    $display("dual_core_0035 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
