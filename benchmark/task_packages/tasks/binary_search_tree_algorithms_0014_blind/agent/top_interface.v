module bst_operations #(
  parameter DATA_WIDTH = 16, parameter ARRAY_SIZE = 5
) (
  input clk, input reset, input start,
  input [DATA_WIDTH-1:0] operation_key,
  input [ARRAY_SIZE*DATA_WIDTH-1:0] data_in,
  input operation, input sort_after_operation,
  output reg [$clog2(ARRAY_SIZE):0] key_position,
  output reg complete_operation, output reg operation_invalid,
  output reg [ARRAY_SIZE*DATA_WIDTH-1:0] out_sorted_data,
  output reg [ARRAY_SIZE*DATA_WIDTH-1:0] out_keys,
  output reg [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] out_left_child,
  output reg [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] out_right_child
);
endmodule
