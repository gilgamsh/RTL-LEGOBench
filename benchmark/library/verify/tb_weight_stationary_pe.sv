module tb_weight_stationary_pe;
  localparam DATA_WIDTH = 8;
  logic clk = 0, reset = 0, load_weight = 0, valid = 0;
  logic [DATA_WIDTH-1:0] input_in = 0, weight = 0, psum_in = 0;
  wire [DATA_WIDTH-1:0] input_out, psum_out;
  logic [DATA_WIDTH-1:0] held_input, held_sum;

  always #5 clk = ~clk;
  weight_stationary_pe #(.DATA_WIDTH(DATA_WIDTH)) dut (.*);

  initial begin
    #2 reset = 1;
    #1;
    if (input_out !== 0 || psum_out !== 0)
      $fatal(1, "PE asynchronous reset failed");
    @(negedge clk); reset = 0; weight = 8'd7; load_weight = 1;
    @(posedge clk); #1; load_weight = 0;

    // Changing the input weight after the load edge must not change the
    // stationary weight used by the MAC.
    @(negedge clk); weight = 8'd99; input_in = 8'd5; psum_in = 8'd3; valid = 1;
    @(posedge clk); #1;
    if (input_out !== 8'd5 || psum_out !== 8'd38)
      $fatal(1, "PE stationary MAC mismatch");

    held_input = input_out;
    held_sum = psum_out;
    @(negedge clk); valid = 0; input_in = 8'd11; psum_in = 8'd22;
    @(posedge clk); #1;
    if (input_out !== held_input || psum_out !== held_sum)
      $fatal(1, "PE failed to hold on invalid cycle");

    @(negedge clk); weight = 8'hff; load_weight = 1;
    @(posedge clk); #1; load_weight = 0;
    @(negedge clk); input_in = 8'hff; psum_in = 8'hff; valid = 1;
    @(posedge clk); #1;
    if (psum_out !== 8'h00)
      $fatal(1, "PE modulo arithmetic mismatch got=%h", psum_out);

    $display("weight-stationary PE PASS");
    $finish;
  end
endmodule
