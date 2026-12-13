`timescale 1ns/1ps
module tb;
  localparam DW = 6;
  localparam N = 5;
  localparam PW = $clog2(N) + 1;
  localparam [DW-1:0] IK = {DW{1'b1}};
  localparam [PW-1:0] IP = {PW{1'b1}};

  reg clk = 0;
  reg reset = 1;
  reg start = 0;
  reg operation = 0;
  reg sort_after_operation = 0;
  reg [DW-1:0] operation_key = 0;
  reg [N*DW-1:0] data_in = 0;
  wire [PW-1:0] key_position;
  wire complete_operation;
  wire operation_invalid;
  wire [N*DW-1:0] out_sorted_data;
  wire [N*DW-1:0] out_keys;
  wire [N*PW-1:0] out_left_child;
  wire [N*PW-1:0] out_right_child;

  bst_operations #(.DATA_WIDTH(DW), .ARRAY_SIZE(N)) dut (.*);
always #5 clk = ~clk;
  initial begin
    data_in={6'd9,6'd5,6'd1,6'd7,6'd3};
    #1; reset=0; #1; reset=1; #1;
    if (complete_operation !== 0 || operation_invalid !== 0) $fatal(1,"reset");
    @(negedge clk); reset=0; operation=0; operation_key=6'd7; sort_after_operation=1; start=1;
    @(negedge clk); start=0;
    wait (complete_operation === 1 || operation_invalid === 1); #1;
    if (operation_invalid !== 0 || key_position !== 3 ||
        out_sorted_data !== {6'd9,6'd7,6'd5,6'd3,6'd1}) $fatal(1,"search and sorted output");
    $display("binary_search_tree_algorithms_0014 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
