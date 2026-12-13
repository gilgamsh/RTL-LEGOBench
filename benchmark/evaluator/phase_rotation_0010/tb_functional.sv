`timescale 1ns/1ps
module tb;
  parameter NBW_IN=8;
  parameter NBW_OUT=NBW_IN*4;
  logic clk=0,rst_async_n=0;
  logic signed [NBW_IN-1:0] i_data_i=0,i_data_q=0;
  logic signed [NBW_OUT-1:0] o_data_i,o_data_q,golden_i,golden_q;
  integer cycle;
  always #5 clk=~clk;
  phase_rotation_viterbi #(.NBW_IN(NBW_IN),.NBW_OUT(NBW_OUT)) dut(.clk(clk),.rst_async_n(rst_async_n),.i_data_i(i_data_i),.i_data_q(i_data_q),.o_data_i(o_data_i),.o_data_q(o_data_q));
  phase_rotation_viterbi_golden #(.NBW_IN(NBW_IN),.NBW_OUT(NBW_OUT)) golden(.clk(clk),.rst_async_n(rst_async_n),.i_data_i(i_data_i),.i_data_q(i_data_q),.o_data_i(golden_i),.o_data_q(golden_q));
  task compare; begin
    #1;
    if(o_data_i!==golden_i || o_data_q!==golden_q)
      $fatal(1,"cycle %0d mismatch input=(%0d,%0d) got=(%0d,%0d) expected=(%0d,%0d)",cycle,i_data_i,i_data_q,o_data_i,o_data_q,golden_i,golden_q);
  end endtask
  task drive(input integer vi,input integer vq); begin
    @(negedge clk); i_data_i=vi; i_data_q=vq;
    @(posedge clk); cycle=cycle+1; compare;
  end endtask
  initial begin
    cycle=0; #2;
    if(o_data_i!=='0 || o_data_q!=='0)$fatal(1,"asynchronous reset did not clear outputs");
    repeat(2) begin @(posedge clk); compare; end
    @(negedge clk); rst_async_n=1;
    drive(0,0); drive(1,-1); drive((1<<(NBW_IN-1))-1,0);
    drive(-(1<<(NBW_IN-1)),(1<<(NBW_IN-1))-1);
    drive(-2,-3); drive(7,11); drive(-17,5); drive(3,-9);
    @(negedge clk); #2 rst_async_n=0; #1;
    if(o_data_i!=='0 || o_data_q!=='0)$fatal(1,"mid-cycle asynchronous reset failed");
    @(negedge clk); rst_async_n=1;
    drive(5,0); drive(0,5); drive(-5,0); drive(0,-5);
    repeat(3) drive(0,0);
    $display("phase_rotation_0010 functional PASS");$finish;
  end
endmodule
