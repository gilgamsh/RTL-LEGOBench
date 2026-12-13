`timescale 1ns/1ps
module tb;
  parameter integer TYPE=3;
  parameter integer ACTIVE=1;
  localparam logic ACTIVE_STATE=(ACTIVE!=0);
  localparam logic INACTIVE_STATE=!ACTIVE_STATE;
  logic reset_in=0, clk_in=0, clk_enable_in=0, data_in=0, output_gate_in=1;
  logic p_out,n_out,p_in=INACTIVE_STATE,n_in=INACTIVE_STATE,data_out,code_error_out;

  hdbn_top #(.encoder_type(TYPE),.pulse_active_state(ACTIVE_STATE)) dut(.*);
always #5 clk_in = ~clk_in;
  initial begin
    #1 reset_in=1; #1;
    if ({p_out,n_out,data_out,code_error_out} !== 0) $fatal(1,"reset");
    // One AMI mark enters the encoder; the public contract has six-cycle latency.
    @(negedge clk_in); reset_in=0; clk_enable_in=1; data_in=1;
    @(negedge clk_in); data_in=0;
    repeat(5) @(posedge clk_in); #1;
    if ((p_out !== 1 || n_out !== 0) && (p_out !== 0 || n_out !== 1)) $fatal(1,"encoded mark");
    output_gate_in=0; #1;
    if ({p_out,n_out} !== 0) $fatal(1,"output gate");
    $display("hdbn_codec_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
