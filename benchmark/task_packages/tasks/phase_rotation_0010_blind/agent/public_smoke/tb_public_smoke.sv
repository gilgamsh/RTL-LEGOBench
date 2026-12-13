module tb;
  logic clk=0,rst_async_n=1; logic signed [7:0] i_data_i=0,i_data_q=0; logic signed [31:0] o_data_i,o_data_q;
  phase_rotation_viterbi dut(.*); always #5 clk=~clk;
  initial begin rst_async_n=0; #1; if(o_data_i!==0 || o_data_q!==0) $fatal; rst_async_n=1; repeat(5) @(posedge clk); $display("phase_rotation_0010 public smoke PASS"); $finish; end
endmodule
