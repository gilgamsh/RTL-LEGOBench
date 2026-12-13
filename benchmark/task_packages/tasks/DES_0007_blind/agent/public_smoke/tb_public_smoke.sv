`timescale 1ns/1ps
module tb;
  parameter NBW_DATA = 64;
  parameter NBW_KEY = 192;
  logic clk = 0, rst_async_n = 1, i_start = 0;
  logic [1:NBW_DATA] i_data = '0;
  logic [1:NBW_KEY] i_key = '0;
  logic o_done;
  logic [1:NBW_DATA] o_data;

  des3_dec dut (.*);
always #5 clk = ~clk;
initial begin
  #1 rst_async_n = 1'b0; #1; if (o_done !== 1'b1 || o_data !== '0) $fatal(1, "reset");
  rst_async_n = 1'b1; repeat (2) @(posedge clk);
  // Equal DES keys reduce triple-DES to the standard DES example.
  @(negedge clk); i_data = 64'h85e813540f0ab405; i_key = {3{64'h133457799bbcdff1}}; i_start = 1'b1;
  @(posedge clk); #1; i_start = 1'b0; repeat (47) @(posedge clk); #1;
  if (o_done !== 1'b1 || o_data !== 64'h0123456789abcdef) $fatal(1, "EDE");
  $display("DES_0007 PASS"); $finish;
end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
