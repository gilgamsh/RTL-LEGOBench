`timescale 1ns/1ps
module tb;
  localparam R=2,C=2,E=2,S=2;
  logic clk=0,rst_async_n=1; logic [0:0] i_col_sel; logic [3:0] i_en_overflow;
  logic [7:0] i_event; logic [3:0] i_data; logic [1:0] i_bypass; logic [0:0] i_raddr; logic [1:0] o_data;
  
  event_array #(.NS_ROWS(R),.NS_COLS(C),.NBW_COL(1),.NBW_STR(S),.NS_EVT(E),.NBW_EVT(1)) dut(.*);
always #5 clk = ~clk;
  initial begin
    i_col_sel=0; i_en_overflow=0; i_event=0; i_data=0; i_bypass=2'b10; i_raddr=0;
    #1 rst_async_n=0; #1; if (o_data !== 0) $fatal(1,"reset");
    // In a 2x2 array with two events per cell, bit 6 is row 0/col 0/event 0.
    @(negedge clk); rst_async_n=1; i_event=8'b01000000;
    @(negedge clk); i_event=0; #1;
    if (o_data !== 1) $fatal(1,"one event");
    $display("event_storing_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
