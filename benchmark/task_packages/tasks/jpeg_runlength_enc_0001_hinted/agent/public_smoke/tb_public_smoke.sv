`timescale 1ns/1ps
module tb;
  logic clk=0,reset_in=1,enable_in=0,dstrb_in=0;
  logic signed [11:0] din_in=0;
  logic [3:0] rlen_out,size_out;
  logic signed [11:0] amp_out;
  logic douten_out,bstart_out;

  jpeg_runlength_enc dut(
    .clk_in(clk),.reset_in(reset_in),.enable_in(enable_in),
    .dstrb_in(dstrb_in),.din_in(din_in),.rlen_out(rlen_out),
    .size_out(size_out),.amp_out(amp_out),.douten_out(douten_out),
    .bstart_out(bstart_out));
always #5 clk = ~clk;
  initial begin
    repeat(2) @(posedge clk); #1;
    if ({rlen_out,size_out,amp_out,douten_out,bstart_out} !== 0) $fatal(1,"reset");
    // DC coefficient -6 has magnitude width 3 and carries the block-start flag.
    @(negedge clk); reset_in=0; enable_in=1; dstrb_in=1; din_in=-12'sd6;
    @(negedge clk); dstrb_in=0; din_in=0;
    repeat(4) @(posedge clk); #1;
    if (douten_out !== 1 || bstart_out !== 1 || rlen_out !== 0 ||
        size_out !== 3 || amp_out !== -12'sd6) $fatal(1,"DC event after five edges");
    $display("jpeg_runlength_enc_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
