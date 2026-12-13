module tb;
  logic clk=0,rst_n=1,bypass=0; logic [31:0] data_in=0; logic [19:0] swizzle_map_flat=0; logic [1:0] operation_mode=0; logic [31:0] final_data_out; logic top_error;
  swizzler_supervisor dut(.*); always #5 clk=~clk;
  initial begin rst_n=0; #1; if(final_data_out!==0 || top_error!==0) $fatal; rst_n=1; repeat(5) @(posedge clk); $display("swizzler_0005 public smoke PASS"); $finish; end
endmodule
