module tb_dynamic_equalizer_helpers;
  localparam TAP_NUM = 7;
  localparam DATA_WIDTH = 16;
  localparam COEFF_WIDTH = 16;

  logic clk = 0;
  logic rst_n = 1;
  always #5 clk = ~clk;

  logic [3:0] noise_index = 0;
  logic signed [15:0] signal_in = 0;
  logic signed [15:0] noise_scale = 0;
  wire signed [15:0] signal_out;

  logic signed [15:0] error_data_real = 0;
  logic signed [15:0] error_data_imag = 0;
  wire signed [15:0] error_real;
  wire signed [15:0] error_imag;

  logic signed [15:0] update_data_real [TAP_NUM-1:0];
  logic signed [15:0] update_data_imag [TAP_NUM-1:0];
  logic signed [15:0] update_error_real = 0;
  logic signed [15:0] update_error_imag = 0;
  wire signed [15:0] coeff_real [TAP_NUM-1:0];
  wire signed [15:0] coeff_imag [TAP_NUM-1:0];

  logic signed [15:0] equalizer_in_real = 0;
  logic signed [15:0] equalizer_in_imag = 0;
  wire signed [15:0] equalizer_out_real;
  wire signed [15:0] equalizer_out_imag;
  integer index;

  awgn noise (
    .noise_index(noise_index), .signal_in(signal_in),
    .noise_scale(noise_scale), .signal_out(signal_out)
  );
  error_calc error_block (
    .data_real(error_data_real), .data_imag(error_data_imag),
    .desired_real('0), .desired_imag('0),
    .error_real(error_real), .error_imag(error_imag)
  );
  coeff_update coefficient_block (
    .clk(clk), .rst_n(rst_n),
    .data_real(update_data_real), .data_imag(update_data_imag),
    .error_real(update_error_real), .error_imag(update_error_imag),
    .coeff_real(coeff_real), .coeff_imag(coeff_imag)
  );
  dynamic_equalizer equalizer (
    .clk(clk), .rst_n(rst_n),
    .data_in_real(equalizer_in_real), .data_in_imag(equalizer_in_imag),
    .data_out_real(equalizer_out_real), .data_out_imag(equalizer_out_imag)
  );

  function automatic signed [15:0] lut(input integer lut_index);
    case (lut_index)
      0: lut =  2048;  1: lut = -1024;  2: lut =   128;  3: lut = -3072;
      4: lut =  1024;  5: lut = -2048;  6: lut =  3072;  7: lut =  -128;
      8: lut =     0;  9: lut =   512; 10: lut =  -512; 11: lut =   256;
     12: lut =  -256; 13: lut =   768; 14: lut =  -768; 15: lut =     0;
      default: lut = 0;
    endcase
  endfunction

  initial begin
    for (index = 0; index < TAP_NUM; index = index + 1) begin
      update_data_real[index] = 0;
      update_data_imag[index] = 0;
    end

    signal_in = 16'sd100;
    noise_scale = 16'sd8192;
    for (index = 0; index < 16; index = index + 1) begin
      noise_index = index[3:0];
      #1;
      if (signal_out !== $signed(16'sd100 + lut(index)))
        $fatal(1, "AWGN LUT mismatch at index %0d", index);
    end
    signal_in = 16'sh7fff;
    noise_index = 0;
    noise_scale = 16'sh7fff;
    #1;
    if (signal_out !== -16'sd24578)
      $fatal(1, "AWGN signed wrap mismatch: %0d", signal_out);

    error_data_real = 16'sd8192;
    error_data_imag = -16'sd8192;
    #1;
    if (error_real !== 0 || error_imag !== 0)
      $fatal(1, "MCMA unit-radius error must be zero");
    error_data_real = 16'sd4096;
    error_data_imag = -16'sd10000;
    #1;
    if (error_real !== -16'sd1536 || error_imag !== -16'sd2451)
      $fatal(1, "MCMA fixed-point error mismatch real=%0d imag=%0d",
             error_real, error_imag);

    #1 rst_n = 0;
    #1;
    if (equalizer_out_real !== 0 || equalizer_out_imag !== 0)
      $fatal(1, "equalizer asynchronous reset failed");
    for (index = 0; index < TAP_NUM; index = index + 1) begin
      if (coeff_real[index] !== ((index == 3) ? 16'sh2000 : 16'sh0000) ||
          coeff_imag[index] !== 0)
        $fatal(1, "coefficient reset seed mismatch at tap %0d", index);
    end

    @(negedge clk); rst_n = 1;
    equalizer_in_real = 16'sd8192;
    equalizer_in_imag = -16'sd8192;
    repeat (3) begin
      @(posedge clk); #1;
      if (equalizer_out_real !== 0 || equalizer_out_imag !== 0)
        $fatal(1, "equalizer center-tap latency too short");
    end
    @(posedge clk); #1;
    if (equalizer_out_real !== 16'sd8192 ||
        equalizer_out_imag !== -16'sd8192)
      $fatal(1, "equalizer identity seed mismatch");
    for (index = 0; index < TAP_NUM; index = index + 1) begin
      if (coeff_real[index] !== ((index == 3) ? 16'sh2000 : 16'sh0000) ||
          coeff_imag[index] !== 0)
        $fatal(1, "zero-error coefficient drift at tap %0d", index);
    end

    @(negedge clk);
    update_data_real[0] = 16'sh7fff;
    update_error_real = 16'sh7fff;
    @(posedge clk); #1;
    if (coeff_real[0] !== -16'sd1 || coeff_imag[0] !== 0)
      $fatal(1, "known coefficient update mismatch real=%0d imag=%0d",
             coeff_real[0], coeff_imag[0]);

    $display("dynamic equalizer helpers PASS");
    $finish;
  end
endmodule
