`timescale 1ns/1ps
module tb;
  localparam CHANNELS=1;
  reg clk_i=0, rstn_i=0, app_clk_i=0, dp_rx_i=1, dn_rx_i=0;
  reg [CHANNELS-1:0] out_ready_i=0, in_valid_i=0;
  reg [8*CHANNELS-1:0] in_data_i=0;
  wire [8*CHANNELS-1:0] out_data_o; wire [CHANNELS-1:0] out_valid_o,in_ready_o;
  wire [10:0] frame_o; wire configured_o,dp_pu_o,tx_en_o,dp_tx_o,dn_tx_o;
  usb_cdc #(.CHANNELS(CHANNELS)) dut(.clk_i,.rstn_i,.app_clk_i,.out_data_o,.out_valid_o,.out_ready_i,.in_data_i,.in_valid_i,.in_ready_o,.frame_o,.configured_o,.dp_pu_o,.tx_en_o,.dp_tx_o,.dn_tx_o,.dp_rx_i,.dn_rx_i);
  always #5 clk_i=~clk_i; always #3 app_clk_i=~app_clk_i;
    initial begin
    #1 rstn_i=1; #1 rstn_i=0; #1;
    if ({configured_o,frame_o,out_valid_o,tx_en_o,dp_pu_o} !== 0) $fatal(1,"reset");
    @(negedge clk_i); rstn_i=1;
    repeat(8) @(posedge clk_i); #1;
    if (configured_o !== 0 || out_valid_o !== 0 || in_ready_o !== 1) $fatal(1,"empty application FIFOs");
    // Without USB consumption, eight application bytes fill the default IN FIFO.
    @(negedge clk_i); in_valid_i=1; in_data_i=8'h3C;
    repeat(8) @(posedge clk_i);
    @(negedge clk_i); in_valid_i=0;
    repeat(4) @(posedge clk_i); #1;
    if (in_ready_o !== 0) $fatal(1,"IN FIFO backpressure");
    $display("usb_cdc_0002 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
