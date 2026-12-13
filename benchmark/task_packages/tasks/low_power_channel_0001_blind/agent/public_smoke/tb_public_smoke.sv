`timescale 1ns/1ps
module tb;
 parameter DEPTH=8,DATA_W=8;
 logic clk=0,reset=0,if_wakeup_i=0,wr_valid_i=0,wr_done_i=0,rd_valid_i=0,qreqn_i=1;
 logic[DATA_W-1:0]wr_payload_i=0,rd_payload_o,held;logic wr_flush_o,qacceptn_o,qactive_o;
 low_power_channel #(.DEPTH(DEPTH),.DATA_W(DATA_W))dut(.*);
always #5 clk = ~clk;
  initial begin
    #1 reset=1; #1;
    if (qacceptn_o !== 1 || qactive_o !== 0 || wr_flush_o !== 0) $fatal(1,"reset");
    @(negedge clk); reset=0; wr_payload_i=8'h5A; wr_valid_i=1;
    @(negedge clk); wr_valid_i=0; rd_valid_i=1; #1;
    if (rd_payload_o !== 8'h5A) $fatal(1,"FIFO head");
    @(negedge clk); rd_valid_i=0; qreqn_i=0; wr_done_i=1;
    repeat(3) @(posedge clk); #1;
    if (qacceptn_o !== 0) $fatal(1,"sleep after draining");
    $display("low_power_channel_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
