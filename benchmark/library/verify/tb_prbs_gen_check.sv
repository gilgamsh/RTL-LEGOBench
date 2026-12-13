module tb_prbs_gen_check;
  localparam WIDTH = 4;
  localparam POLY_LENGTH = 7;
  localparam POLY_TAP = 3;
  logic clk = 0, rst = 1;
  logic [WIDTH-1:0] checker_input = 0;
  wire [WIDTH-1:0] generator_output, checker_output;
  logic [POLY_LENGTH-1:0] model_state, next_state;
  logic [WIDTH-1:0] expected_word, held_output;
  integer cycle;

  always #5 clk = ~clk;
  prbs_gen_check #(
    .CHECK_MODE(0), .POLY_LENGTH(POLY_LENGTH),
    .POLY_TAP(POLY_TAP), .WIDTH(WIDTH)
  ) generator (
    .clk(clk), .rst(rst), .data_in('0), .data_out(generator_output)
  );
  prbs_gen_check #(
    .CHECK_MODE(1), .POLY_LENGTH(POLY_LENGTH),
    .POLY_TAP(POLY_TAP), .WIDTH(WIDTH)
  ) checker_dut (
    .clk(clk), .rst(rst), .data_in(checker_input), .data_out(checker_output)
  );

  task automatic step(
    input logic [POLY_LENGTH-1:0] state_in,
    output logic [WIDTH-1:0] word,
    output logic [POLY_LENGTH-1:0] state_out
  );
    logic [POLY_LENGTH-1:0] state;
    logic feedback;
    integer bit_index;
    begin
      state = state_in;
      word = 0;
      for (bit_index = 0; bit_index < WIDTH; bit_index++) begin
        feedback = state[POLY_LENGTH-POLY_TAP] ^ state[0];
        word[bit_index] = feedback;
        state = {feedback, state[POLY_LENGTH-1:1]};
      end
      state_out = state;
    end
  endtask

  initial begin
    repeat (2) @(posedge clk);
    #1;
    if (generator_output !== {WIDTH{1'b1}} ||
        checker_output !== {WIDTH{1'b1}})
      $fatal(1, "PRBS synchronous reset output mismatch");
    @(negedge clk); rst = 0;
    model_state = {POLY_LENGTH{1'b1}};
    for (cycle = 0; cycle < 6; cycle++) begin
      step(model_state, expected_word, next_state);
      checker_input = expected_word;
      @(posedge clk); #1;
      if (generator_output !== expected_word || checker_output !== 0)
        $fatal(1, "PRBS generator/checker mismatch cycle %0d", cycle);
      model_state = next_state;
    end

    step(model_state, expected_word, next_state);
    checker_input = expected_word ^ 4'b0001;
    @(posedge clk); #1;
    if (checker_output == 0 || !checker_output[0])
      $fatal(1, "PRBS checker failed to report mismatch got=%b expected_word=%b",
             checker_output, expected_word);

    held_output = generator_output;
    @(negedge clk); rst = 1;
    #1;
    if (generator_output !== held_output)
      $fatal(1, "PRBS reset acted asynchronously");
    @(posedge clk); #1;
    if (generator_output !== {WIDTH{1'b1}})
      $fatal(1, "PRBS reset did not reseed");
    $display("PRBS helper PASS");
    $finish;
  end
endmodule
