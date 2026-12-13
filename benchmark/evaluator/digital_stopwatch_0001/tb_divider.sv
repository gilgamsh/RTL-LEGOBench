`timescale 1ns/1ps
module tb_divider;
  parameter integer CLK_FREQ=3;
  localparam integer PARTIAL=(CLK_FREQ>1)?(CLK_FREQ/2):0;
  logic clk=0,reset=1,start_stop=0;
  logic [5:0] seconds,minutes;
  logic hour,second_pulse,minute_pulse,hour_pulse,beep;
  dig_stopwatch_top #(.CLK_FREQ(CLK_FREQ)) dut(.*);
  always #5 clk=~clk;

  initial begin
    repeat(2) @(posedge clk);
    @(negedge clk); reset=0; start_stop=1;
    repeat(CLK_FREQ) @(posedge clk);
    @(negedge clk);
    if(seconds!==1) $fatal(1,"CLK_FREQ=%0d first tick mismatch",CLK_FREQ);

    repeat(PARTIAL) @(posedge clk);
    @(negedge clk); start_stop=0;
    repeat(CLK_FREQ+2) @(posedge clk);
    @(negedge clk);
    if(seconds!==1) $fatal(1,"CLK_FREQ=%0d pause changed time",CLK_FREQ);
    start_stop=1;
    repeat(CLK_FREQ-PARTIAL) @(posedge clk);
    @(negedge clk);
    if(seconds!==2) $fatal(1,"CLK_FREQ=%0d pause lost divider state",CLK_FREQ);
    $display("divider CLK_FREQ=%0d PASS",CLK_FREQ);
    $finish;
  end
endmodule
