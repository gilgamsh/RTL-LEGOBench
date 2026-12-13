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
  integer failures = 0;
  integer cycles;

  bst_operations #(.DATA_WIDTH(DW), .ARRAY_SIZE(N)) dut (.*);
  always #5 clk = ~clk;

  task automatic launch(input bit op, input [DW-1:0] key, input bit sort);
    begin
      @(negedge clk);
      operation = op;
      operation_key = key;
      sort_after_operation = sort;
      start = 1;
      @(negedge clk);
      start = 0;
      cycles = 0;
      while (!complete_operation && !operation_invalid && cycles < 256) begin
        @(posedge clk); #1;
        cycles = cycles + 1;
      end
      if (cycles >= 256) begin
        $display("operation timeout op=%0d key=%0d", op, key);
        failures = failures + 1;
      end
    end
  endtask

  task automatic expect_word(
      input [N*DW-1:0] actual,
      input [N*DW-1:0] expected,
      input [255:0] label);
    begin
      if (actual !== expected) begin
        $display("%0s mismatch got=%h expected=%h", label, actual, expected);
        failures = failures + 1;
      end
    end
  endtask

  initial begin
    data_in = {6'd5, 6'd20, 6'd1, 6'd10, 6'd3};
    repeat (2) @(posedge clk);
    reset = 0;

    // Search returns the in-order rank and preserves the constructed tree.
    launch(0, 6'd10, 1);
    if (!complete_operation || operation_invalid || key_position !== 3)
      failures = failures + 1;
    expect_word(out_keys, {6'd5,6'd20,6'd1,6'd10,6'd3}, "search keys");
    expect_word(out_sorted_data, {6'd20,6'd10,6'd5,6'd3,6'd1}, "search sorted");
    if (out_left_child[0*PW +: PW] !== 2 ||
        out_right_child[0*PW +: PW] !== 1 ||
        out_left_child[1*PW +: PW] !== 4 ||
        out_right_child[1*PW +: PW] !== 3)
      failures = failures + 1;

    // Disabling sort fills the complete sorted output with INVALID_KEY.
    launch(0, 6'd1, 0);
    if (!complete_operation || operation_invalid || key_position !== 0)
      failures = failures + 1;
    expect_word(out_sorted_data, {N{IK}}, "sort disabled");

    // Deleting a two-child node copies its successor and invalidates its slot.
    launch(1, 6'd10, 1);
    if (!complete_operation || operation_invalid || key_position !== IP)
      failures = failures + 1;
    expect_word(out_keys, {6'd5,IK,6'd1,6'd20,6'd3}, "delete two-child keys");
    expect_word(out_sorted_data, {IK,6'd20,6'd5,6'd3,6'd1}, "delete sorted");
    if (out_left_child[1*PW +: PW] !== 4 ||
        out_right_child[1*PW +: PW] !== IP)
      failures = failures + 1;

    // Missing keys and malformed input are invalid operations.
    launch(0, 6'd11, 1);
    if (!operation_invalid || complete_operation || key_position !== IP)
      failures = failures + 1;

    data_in = {6'd5,6'd20,IK,6'd10,6'd3};
    launch(0, 6'd10, 1);
    if (!operation_invalid || complete_operation ||
        out_keys !== {N{IK}} || out_sorted_data !== {N{IK}})
      failures = failures + 1;

    data_in = {6'd5,6'd20,6'd3,6'd10,6'd3};
    launch(1, 6'd3, 0);
    if (!operation_invalid || complete_operation)
      failures = failures + 1;

    // Reset is asynchronous active high and clears every visible output.
    data_in = {6'd5,6'd20,6'd1,6'd10,6'd3};
    @(negedge clk); operation = 0; operation_key = 10; start = 1;
    @(negedge clk); start = 0;
    #2 reset = 1; #1;
    if ({key_position,complete_operation,operation_invalid} !== {IP,2'b00} ||
        out_keys !== {N{IK}} || out_sorted_data !== {N{IK}} ||
        out_left_child !== {N*PW{1'b1}} ||
        out_right_child !== {N*PW{1'b1}}) begin
      $display("asynchronous reset mismatch");
      failures = failures + 1;
    end

    if (failures) $fatal(1, "BST failure %0d", failures);
    $display("binary_search_tree_algorithms_0014 functional PASS");
    $finish;
  end
endmodule

module tb_param #(
  parameter DW = 6,
  parameter N = 5,
  parameter BAD_INPUT = 0
);
  localparam PW=$clog2(N)+1;
  localparam [DW-1:0] IK={DW{1'b1}};
  localparam [PW-1:0] IP={PW{1'b1}};
  reg clk=0,reset=1,start=0,operation=0,sort_after_operation=1;
  reg [DW-1:0] operation_key;
  reg [N*DW-1:0] data_in;
  wire [PW-1:0] key_position;
  wire complete_operation,operation_invalid;
  wire [N*DW-1:0] out_sorted_data,out_keys;
  wire [N*PW-1:0] out_left_child,out_right_child;
  integer i,cycles;
  bst_operations #(.DATA_WIDTH(DW),.ARRAY_SIZE(N)) dut(.*);
  always #5 clk=~clk;

  initial begin
    data_in='0;
    for(i=0;i<N;i=i+1)
      data_in[i*DW +: DW]=i+1;
    if(BAD_INPUT)
      data_in[(N/2)*DW +: DW]=IK;
    operation_key=N;
    repeat(2) @(posedge clk); reset=0;
    @(negedge clk); start=1;
    @(negedge clk); start=0;
    cycles=0;
    while(!complete_operation && !operation_invalid && cycles<1024) begin
      @(posedge clk); #1; cycles=cycles+1;
    end
    if(cycles>=1024)
      $fatal(1,"parameterized operation timeout DW=%0d N=%0d",DW,N);
    if(BAD_INPUT) begin
      if(!operation_invalid || complete_operation || key_position!==IP ||
         out_keys!=={N{IK}} || out_sorted_data!=={N{IK}})
        $fatal(1,"invalid parameterized case mismatch DW=%0d N=%0d",DW,N);
    end else begin
      if(operation_invalid || !complete_operation || key_position!==N-1 ||
         out_keys!==data_in || out_sorted_data!==data_in)
        $fatal(1,"valid parameterized case mismatch DW=%0d N=%0d",DW,N);
    end
    $display("binary_search_tree_algorithms_0014 parameterized PASS DW=%0d N=%0d BAD=%0d",
             DW,N,BAD_INPUT);
    $finish;
  end
endmodule
