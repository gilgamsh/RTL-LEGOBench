`timescale 1ns/1ps

module tb #(
  parameter integer W = 4,
  parameter integer L = 7,
  parameter integer T = 3
);
  logic clk = 1'b0;
  logic normal_rst = 1'b1, normal_bypass = 1'b0, normal_valid = 1'b0;
  logic [W-1:0] normal_din = '0, normal_dout;
  logic normal_vout;
  logic [31:0] normal_count;
  logic checker_rst = 1'b1, checker_bypass = 1'b0, checker_valid = 1'b0;
  logic [W-1:0] checker_din = '0, checker_dout;
  logic checker_vout;
  logic [31:0] checker_count;

  scrambler_descrambler #(
    .WIDTH(W), .POLY_LENGTH(L), .POLY_TAP(T), .CHECK_MODE(1'b0)
  ) normal_dut (
    .clk, .rst(normal_rst), .bypass_scrambling(normal_bypass),
    .data_in(normal_din), .valid_in(normal_valid), .data_out(normal_dout),
    .valid_out(normal_vout), .bit_count(normal_count)
  );

  scrambler_descrambler #(
    .WIDTH(W), .POLY_LENGTH(L), .POLY_TAP(T), .CHECK_MODE(1'b1)
  ) checker_dut (
    .clk, .rst(checker_rst), .bypass_scrambling(checker_bypass),
    .data_in(checker_din), .valid_in(checker_valid), .data_out(checker_dout),
    .valid_out(checker_vout), .bit_count(checker_count)
  );

  always #5 clk = ~clk;

  task automatic generator_step(
    input logic [1:L] state_in,
    output logic [W-1:0] word,
    output logic [1:L] state_out
  );
    logic [1:L] state;
    logic feedback;
    integer i;
    begin
      state = state_in;
      word = '0;
      for (i = 0; i < W; i = i + 1) begin
        feedback = state[T] ^ state[L];
        word[i] = feedback;
        state = {feedback, state[1:L-1]};
      end
      state_out = state;
    end
  endtask

  task automatic checker_step(
    input logic [1:L] state_in,
    input logic [W-1:0] word_in,
    output logic [W-1:0] mismatch,
    output logic [1:L] state_out
  );
    logic [1:L] state;
    logic feedback;
    integer i;
    begin
      state = state_in;
      mismatch = '0;
      for (i = 0; i < W; i = i + 1) begin
        feedback = state[T] ^ state[L];
        mismatch[i] = feedback ^ word_in[i];
        state = {word_in[i], state[1:L-1]};
      end
      state_out = state;
    end
  endtask

  task automatic reset_normal;
    begin
      normal_rst = 1'b1;
      normal_bypass = 1'b0;
      normal_valid = 1'b0;
      normal_din = '0;
      repeat (2) @(posedge clk);
      @(negedge clk);
      normal_rst = 1'b0;
    end
  endtask

  task automatic reset_checker;
    begin
      checker_rst = 1'b1;
      checker_bypass = 1'b0;
      checker_valid = 1'b0;
      checker_din = '0;
      repeat (2) @(posedge clk);
      @(negedge clk);
      checker_rst = 1'b0;
    end
  endtask

  logic [1:L] model_state, next_state;
  logic [W-1:0] prbs_word, expected;
  integer cycle;

  initial begin
    reset_normal();
    model_state = {L{1'b1}};
    for (cycle = 0; cycle < 4; cycle = cycle + 1) begin
      generator_step(model_state, prbs_word, next_state);
      model_state = next_state;
      normal_din = W'(cycle * 3 + 1);
      expected = normal_din ^ prbs_word;
      normal_valid = 1'b1;
      @(posedge clk); #1;
      if (!normal_vout || normal_dout !== expected)
        $fatal(1, "normal mismatch cycle=%0d expected=%h got=%h valid=%b",
               cycle, expected, normal_dout, normal_vout);
    end
    @(negedge clk);
    normal_valid = 1'b0;
    @(posedge clk); #1;
    if (normal_vout) $fatal(1, "normal valid asserted for an invalid slot");
    if (normal_count !== 32'(4 * W))
      $fatal(1, "normal count mismatch expected=%0d got=%0d", 4 * W, normal_count);

    reset_normal();
    normal_bypass = 1'b1;
    normal_din = {W{1'b1}} ^ W'(3);
    normal_valid = 1'b1;
    expected = normal_din;
    @(posedge clk); #1;
    if (!normal_vout || normal_dout !== expected)
      $fatal(1, "normal bypass mismatch expected=%h got=%h", expected, normal_dout);
    if (normal_count !== 32'(W))
      $fatal(1, "normal bypass count mismatch expected=%0d got=%0d", W, normal_count);

    reset_checker();
    model_state = {L{1'b1}};
    for (cycle = 0; cycle < 4; cycle = cycle + 1) begin
      generator_step(model_state, prbs_word, next_state);
      model_state = next_state;
      checker_din = prbs_word;
      checker_valid = 1'b1;
      @(posedge clk); #1;
      if (cycle == 0) begin
        if (checker_vout) $fatal(1, "checker valid asserted one cycle too early");
      end else if (!checker_vout || checker_dout !== '0) begin
        $fatal(1, "checker expected no mismatch cycle=%0d got=%h valid=%b",
               cycle, checker_dout, checker_vout);
      end
    end

    generator_step(model_state, prbs_word, next_state);
    checker_din = prbs_word ^ W'(1);
    checker_step(model_state, checker_din, expected, next_state);
    checker_valid = 1'b1;
    @(posedge clk); #1;
    if (!checker_vout || checker_dout !== '0)
      $fatal(1, "checker pipeline lost preceding correct word");
    @(negedge clk);
    checker_valid = 1'b0;
    checker_din = '0;
    @(posedge clk); #1;
    if (!checker_vout || checker_dout !== expected)
      $fatal(1, "checker mismatch expected=%h got=%h valid=%b",
             expected, checker_dout, checker_vout);
    @(posedge clk); #1;
    if (checker_vout) $fatal(1, "checker valid asserted for an invalid slot");
    if (checker_count !== 32'(5 * W))
      $fatal(1, "checker count mismatch expected=%0d got=%0d", 5 * W, checker_count);

    reset_checker();
    checker_bypass = 1'b1;
    checker_din = {W{1'b1}} ^ W'(5);
    checker_valid = 1'b1;
    expected = checker_din;
    @(posedge clk); #1;
    if (!checker_vout || checker_dout !== expected)
      $fatal(1, "checker bypass mismatch expected=%h got=%h valid=%b",
             expected, checker_dout, checker_vout);
    if (checker_count !== 32'(W))
      $fatal(1, "checker bypass count mismatch expected=%0d got=%0d", W, checker_count);

    checker_rst = 1'b1;
    #1;
    if (!checker_vout || checker_count !== 32'(W))
      $fatal(1, "reset acted asynchronously");
    @(posedge clk); #1;
    if (checker_vout || checker_count !== 32'd0)
      $fatal(1, "checker reset did not clear valid/count");

    $display("prbs_0001 functional PASS W=%0d L=%0d T=%0d", W, L, T);
    $finish;
  end
endmodule
