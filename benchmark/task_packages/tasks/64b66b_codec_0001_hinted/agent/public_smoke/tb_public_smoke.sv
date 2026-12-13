`timescale 1ns/1ps
module tb;
  logic clk = 0, rst = 1;
  logic [63:0] enc_data_in, dec_data_out;
  logic [7:0] enc_control_in, dec_control_out;
  logic [65:0] enc_data_out, dec_data_in;
  logic dec_data_valid_in, dec_sync_error, dec_error_out;

  top_64b66b_codec dut (
    .clk_in(clk), .rst_in(rst), .enc_data_in(enc_data_in),
    .enc_control_in(enc_control_in), .enc_data_out(enc_data_out),
    .dec_data_valid_in(dec_data_valid_in), .dec_data_in(dec_data_in),
    .dec_data_out(dec_data_out), .dec_control_out(dec_control_out),
    .dec_sync_error(dec_sync_error), .dec_error_out(dec_error_out));
always #5 clk = ~clk;
  initial begin
    enc_data_in=0; enc_control_in=0; dec_data_valid_in=0; dec_data_in=0;
    repeat(2) @(posedge clk); #1;
    if ({enc_data_out,dec_data_out,dec_control_out,dec_sync_error,dec_error_out} !== '0) $fatal(1,"reset");
    // A data-only block adds sync header 01; decoding strips it.
    @(negedge clk); rst=0; enc_data_in=64'h0123456789abcdef;
    dec_data_in={2'b01,64'hfedcba9876543210}; dec_data_valid_in=1;
    @(posedge clk); #1;
    if (enc_data_out !== {2'b01,64'h0123456789abcdef} ||
        dec_data_out !== 64'hfedcba9876543210 || dec_control_out !== 0 ||
        dec_sync_error !== 0 || dec_error_out !== 0) $fatal(1,"data block");
    @(negedge clk); dec_data_valid_in=0; dec_data_in=0;
    @(posedge clk); #1;
    if (dec_data_out !== 64'hfedcba9876543210) $fatal(1,"decoder hold");
    $display("64b66b_codec_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
