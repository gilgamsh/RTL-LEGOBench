module tb;
  logic clk = 0;
  logic rst_n = 1;
  logic [3:0] noise_index = 0;
  logic signed [15:0] noise_scale = 0;
  logic signed [15:0] data_in_real = 0;
  logic signed [15:0] data_in_imag = 0;
  logic signed [15:0] data_out_real;
  logic signed [15:0] data_out_imag;
  logic signed [15:0] expected_adapt;
  integer adapt_step;

  equalizer_top dut (.*);
  always #5 clk = ~clk;

  task automatic sample_and_check(
    input logic signed [15:0] sample_real,
    input logic signed [15:0] sample_imag,
    input logic [3:0] index,
    input logic signed [15:0] scale,
    input logic signed [15:0] expected_real,
    input logic signed [15:0] expected_imag
  );
    begin
      @(negedge clk);
      data_in_real = sample_real;
      data_in_imag = sample_imag;
      noise_index = index;
      noise_scale = scale;
      @(posedge clk); #1;
      if (data_out_real !== expected_real || data_out_imag !== expected_imag)
        $fatal(1, "integration mismatch expected (%0d,%0d) got (%0d,%0d)",
               expected_real, expected_imag, data_out_real, data_out_imag);
    end
  endtask

  initial begin
    if (dut.TAP_NUM != 7 || dut.DATA_WIDTH != 16 ||
        dut.COEFF_WIDTH != 16 || dut.MU != 15 || dut.LUT_SIZE != 16)
      $fatal(1, "default parameter mismatch");

    #1 rst_n = 0;
    #1;
    if (data_out_real !== 0 || data_out_imag !== 0)
      $fatal(1, "asynchronous reset outputs %h %h", data_out_real, data_out_imag);
    @(negedge clk); rst_n = 1;

    // Every noisy input below is exactly +/-1.0 in Q2.13. MCMA error is
    // therefore zero, so the reset-seeded center tap remains an identity.
    // Four different LUT/scale combinations prove independent I/Q AWGN paths.
    sample_and_check( 16'sd6144, -16'sd10240, 4'd0,  16'sd8192, 0, 0);
    sample_and_check(-16'sd5120,  16'sd11264, 4'd3,  16'sd8192, 0, 0);
    sample_and_check( 16'sd7168,  -16'sd9216, 4'd1, -16'sd8192, 0, 0);
    sample_and_check(16'sd11264,  -16'sd5120, 4'd6, -16'sd8192,
                     16'sd8192, -16'sd8192);
    sample_and_check(-16'sd8192,  16'sd8192, 4'd8, 0,
                    -16'sd8192,  16'sd8192);
    sample_and_check( 16'sd8192, -16'sd8192, 4'd8, 0,
                     16'sd8192, -16'sd8192);
    sample_and_check(-16'sd8192, -16'sd8192, 4'd8, 0,
                     16'sd8192, -16'sd8192);
    sample_and_check( 16'sd8192,  16'sd8192, 4'd8, 0,
                    -16'sd8192,  16'sd8192);
    sample_and_check( 16'sd8192,  16'sd8192, 4'd8, 0,
                     16'sd8192, -16'sd8192);
    sample_and_check( 16'sd8192,  16'sd8192, 4'd8, 0,
                    -16'sd8192, -16'sd8192);

    // Exercise signed two's-complement wrap at the AWGN/top boundary.
    #2 rst_n = 0; #1; rst_n = 1;
    sample_and_check(16'sh7fff, 16'sh7fff, 4'd0, 16'sh7fff, 0, 0);
    sample_and_check(0, 0, 4'd8, 0, 0, 0);
    sample_and_check(0, 0, 4'd8, 0, 0, 0);
    sample_and_check(0, 0, 4'd8, 0, -16'sd24578, -16'sd24578);

    // Probe deterministic adaptation after a fresh reset.
    #2 rst_n = 0; #1; rst_n = 1;
    data_in_real = 16'sd32767; data_in_imag = 0;
    noise_index = 8; noise_scale = 0;
    for (adapt_step = 0; adapt_step < 12; adapt_step = adapt_step + 1) begin
      @(posedge clk); #1;
      case (adapt_step)
        0, 1, 2: expected_adapt = 0;
        3: expected_adapt = 32767;
        4: expected_adapt = 32751;
        5: expected_adapt = 32731;
        6: expected_adapt = 32707;
        7: expected_adapt = 32679;
        8: expected_adapt = 32651;
        9: expected_adapt = 32623;
        10: expected_adapt = 32595;
        default: expected_adapt = 32567;
      endcase
      if (data_out_real !== expected_adapt || data_out_imag !== 0)
        $fatal(1, "coefficient update mismatch step %0d expected %0d got %0d",
               adapt_step, expected_adapt, data_out_real);
    end

    #2 rst_n = 0;
    #1;
    if (data_out_real !== 0 || data_out_imag !== 0)
      $fatal(1, "midstream asynchronous reset failed");
    $display("dynamic_equalizer_0008 functional PASS");
    $finish;
  end
endmodule
