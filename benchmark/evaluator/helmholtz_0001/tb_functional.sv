`timescale 1ns/1ps
module tb;
  logic clk = 0, rst = 1, calibrate = 0, mod_enable = 0;
  logic signed [15:0] audio_in = 0;
  logic [15:0] base_freq = 16'd100;
  logic [7:0] q_factor = 8'd64;
  logic [2:0] cal_done_flags;
  logic signed [15:0] audio_out;
  integer cycles, nonzero_seen, extreme_step;
  logic signed [15:0] held_output;
  logic signed [15:0] expected_extreme;

  always #5 clk = ~clk;
  helmholtz_top_module dut (.*);

  task automatic wait_for_calibration(input integer limit);
    begin
      cycles = 0;
      while (cal_done_flags !== 3'b111 && cycles < limit) begin
        @(posedge clk); #1;
        cycles++;
      end
      if (cal_done_flags !== 3'b111)
        $fatal(1, "calibration timeout flags=%b", cal_done_flags);
    end
  endtask

  initial begin
    repeat (2) @(posedge clk);
    #1;
    if (cal_done_flags !== 0 || audio_out !== 0)
      $fatal(1, "synchronous reset state mismatch");

    // Static target at the reset frequency must calibrate quickly.
    @(negedge clk); rst = 0; calibrate = 1; base_freq = 16'd100;
    wait_for_calibration(10);
    @(negedge clk); calibrate = 0; audio_in = 16'sd8000;
    nonzero_seen = 0;
    repeat (12) begin
      @(posedge clk); #1;
      if (audio_out != 0) nonzero_seen = 1;
      if (audio_out > 16'sd20480 || audio_out < -16'sd20480)
        $fatal(1, "soft clipper output exceeded range: %0d", audio_out);
    end
    if (!nonzero_seen) $fatal(1, "processing produced no audio");

    // Reset is synchronous: state is retained until the next rising edge.
    while (audio_out == 0) @(posedge clk);
    held_output = audio_out;
    @(negedge clk); rst = 1;
    #1;
    if (audio_out !== held_output)
      $fatal(1, "reset acted asynchronously");
    @(posedge clk); #1;
    if (cal_done_flags !== 0 || audio_out !== 0)
      $fatal(1, "rising-edge reset failed");

    // Accumulate a modulation offset while idle, hold it, then calibrate.
    // The low-band target is now 116 rather than 100, so lock cannot be the
    // immediate unmodulated result.
    @(negedge clk); rst = 0; calibrate = 0; mod_enable = 1;
    repeat (16) @(posedge clk);
    @(negedge clk); mod_enable = 0; calibrate = 1; base_freq = 16'd100;
    repeat (5) @(posedge clk);
    #1;
    if (cal_done_flags === 3'b111)
      $fatal(1, "modulation offset was ignored");
    wait_for_calibration(100);

    // Zero target is legal and must not divide by zero.
    @(negedge clk); rst = 1;
    @(posedge clk);
    @(negedge clk); rst = 0; calibrate = 1;
    base_freq = 0; mod_enable = 0;
    wait_for_calibration(8);

    // Exercise extreme signed audio after zero-frequency calibration.
    @(negedge clk); calibrate = 0; audio_in = 16'sh7fff;
    for (extreme_step = 0; extreme_step < 20; extreme_step++) begin
      @(posedge clk); #1;
      audio_in = -audio_in;
      if (audio_out > 16'sd20480 || audio_out < -16'sd20480)
        $fatal(1, "extreme sample escaped clipper: %0d", audio_out);
      case (extreme_step)
        0, 1: expected_extreme = 0;
        2: expected_extreme = -16'sd105;
        3: expected_extreme = 16'sd85;
        4: expected_extreme = -16'sd105;
        5: expected_extreme = -16'sd94;
        6: expected_extreme = 16'sd78;
        default: expected_extreme = -16'sd94;
      endcase
      if (extreme_step < 8 && audio_out !== expected_extreme)
        $fatal(1, "clipper sequence mismatch step %0d expected %0d got %0d",
               extreme_step, expected_extreme, audio_out);
    end

    $display("helmholtz_0001 functional PASS");
    $finish;
  end
endmodule
