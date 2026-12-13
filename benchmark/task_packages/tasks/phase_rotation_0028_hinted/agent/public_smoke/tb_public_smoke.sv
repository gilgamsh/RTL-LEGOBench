module tb;
  localparam int NS=64; logic clk=0,rst_async_n=1,i_valid=0,i_enable=0,i_proc_pol=0; logic [5:0] i_proc_pos=0; logic [9:0] i_static_threshold=0; logic [511:0] i_data_i=0,i_data_q=0; logic o_proc_detected;
  detect_sequence dut(.*); always #5 clk=~clk;
  initial begin rst_async_n=0; #1; if(o_proc_detected!==0) $fatal; rst_async_n=1; repeat(5) @(posedge clk); if(o_proc_detected!==0) $fatal; $display("phase_rotation_0028 public smoke PASS"); $finish; end
endmodule
