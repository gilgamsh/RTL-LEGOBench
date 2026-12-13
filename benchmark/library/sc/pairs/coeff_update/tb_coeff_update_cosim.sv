// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_coeff_update_cosim;
  localparam integer TAP_NUM = 7;
  localparam integer DATA_WIDTH = 16;
  localparam integer COEFF_WIDTH = 16;
  localparam integer MU = 15;
  localparam integer AUX_WIDTH = DATA_WIDTH+COEFF_WIDTH+1;
  localparam integer CENTER_TAP = (TAP_NUM-1)/2;

  reg clk;
  reg rst_n;
  reg [DATA_WIDTH-1:0] error_real;
  reg [DATA_WIDTH-1:0] error_imag;
  reg [DATA_WIDTH-1:0] data_real_0;
  reg [DATA_WIDTH-1:0] data_real_1;
  reg [DATA_WIDTH-1:0] data_real_2;
  reg [DATA_WIDTH-1:0] data_real_3;
  reg [DATA_WIDTH-1:0] data_real_4;
  reg [DATA_WIDTH-1:0] data_real_5;
  reg [DATA_WIDTH-1:0] data_real_6;
  reg [DATA_WIDTH-1:0] data_imag_0;
  reg [DATA_WIDTH-1:0] data_imag_1;
  reg [DATA_WIDTH-1:0] data_imag_2;
  reg [DATA_WIDTH-1:0] data_imag_3;
  reg [DATA_WIDTH-1:0] data_imag_4;
  reg [DATA_WIDTH-1:0] data_imag_5;
  reg [DATA_WIDTH-1:0] data_imag_6;
  wire [COEFF_WIDTH-1:0] coeff_real_0;
  wire [COEFF_WIDTH-1:0] coeff_real_1;
  wire [COEFF_WIDTH-1:0] coeff_real_2;
  wire [COEFF_WIDTH-1:0] coeff_real_3;
  wire [COEFF_WIDTH-1:0] coeff_real_4;
  wire [COEFF_WIDTH-1:0] coeff_real_5;
  wire [COEFF_WIDTH-1:0] coeff_real_6;
  wire [COEFF_WIDTH-1:0] coeff_imag_0;
  wire [COEFF_WIDTH-1:0] coeff_imag_1;
  wire [COEFF_WIDTH-1:0] coeff_imag_2;
  wire [COEFF_WIDTH-1:0] coeff_imag_3;
  wire [COEFF_WIDTH-1:0] coeff_imag_4;
  wire [COEFF_WIDTH-1:0] coeff_imag_5;
  wire [COEFF_WIDTH-1:0] coeff_imag_6;
  reg signed [DATA_WIDTH-1:0] data_real [TAP_NUM-1:0];
  reg signed [DATA_WIDTH-1:0] data_imag [TAP_NUM-1:0];
  wire signed [COEFF_WIDTH-1:0] coeff_real [TAP_NUM-1:0];
  wire signed [COEFF_WIDTH-1:0] coeff_imag [TAP_NUM-1:0];
  assign coeff_real_0 = coeff_real[0];
  assign coeff_real_1 = coeff_real[1];
  assign coeff_real_2 = coeff_real[2];
  assign coeff_real_3 = coeff_real[3];
  assign coeff_real_4 = coeff_real[4];
  assign coeff_real_5 = coeff_real[5];
  assign coeff_real_6 = coeff_real[6];
  assign coeff_imag_0 = coeff_imag[0];
  assign coeff_imag_1 = coeff_imag[1];
  assign coeff_imag_2 = coeff_imag[2];
  assign coeff_imag_3 = coeff_imag[3];
  assign coeff_imag_4 = coeff_imag[4];
  assign coeff_imag_5 = coeff_imag[5];
  assign coeff_imag_6 = coeff_imag[6];

  coeff_update #(
    .TAP_NUM(TAP_NUM),
    .DATA_WIDTH(DATA_WIDTH),
    .COEFF_WIDTH(COEFF_WIDTH),
    .MU(MU)
  ) dut (
    .clk(clk),
    .rst_n(rst_n),
    .error_real(error_real),
    .error_imag(error_imag),
    .data_real(data_real),
    .data_imag(data_imag),
    .coeff_real(coeff_real),
    .coeff_imag(coeff_imag)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_rst_n;
  reg [DATA_WIDTH-1:0] s_error_real;
  reg [DATA_WIDTH-1:0] s_error_imag;
  reg [DATA_WIDTH-1:0] s_data_real_0;
  reg [DATA_WIDTH-1:0] s_data_real_1;
  reg [DATA_WIDTH-1:0] s_data_real_2;
  reg [DATA_WIDTH-1:0] s_data_real_3;
  reg [DATA_WIDTH-1:0] s_data_real_4;
  reg [DATA_WIDTH-1:0] s_data_real_5;
  reg [DATA_WIDTH-1:0] s_data_real_6;
  reg [DATA_WIDTH-1:0] s_data_imag_0;
  reg [DATA_WIDTH-1:0] s_data_imag_1;
  reg [DATA_WIDTH-1:0] s_data_imag_2;
  reg [DATA_WIDTH-1:0] s_data_imag_3;
  reg [DATA_WIDTH-1:0] s_data_imag_4;
  reg [DATA_WIDTH-1:0] s_data_imag_5;
  reg [DATA_WIDTH-1:0] s_data_imag_6;
  reg [COEFF_WIDTH-1:0] e_coeff_real_0;
  reg [COEFF_WIDTH-1:0] e_coeff_real_1;
  reg [COEFF_WIDTH-1:0] e_coeff_real_2;
  reg [COEFF_WIDTH-1:0] e_coeff_real_3;
  reg [COEFF_WIDTH-1:0] e_coeff_real_4;
  reg [COEFF_WIDTH-1:0] e_coeff_real_5;
  reg [COEFF_WIDTH-1:0] e_coeff_real_6;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_0;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_1;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_2;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_3;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_4;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_5;
  reg [COEFF_WIDTH-1:0] e_coeff_imag_6;
  reg [2047:0] stim_file, exp_file;

  initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    rst_n = 1'b0;
    error_real = '0;
    error_imag = '0;
    data_real_0 = '0;
    data_real_1 = '0;
    data_real_2 = '0;
    data_real_3 = '0;
    data_real_4 = '0;
    data_real_5 = '0;
    data_real_6 = '0;
    data_imag_0 = '0;
    data_imag_1 = '0;
    data_imag_2 = '0;
    data_imag_3 = '0;
    data_imag_4 = '0;
    data_imag_5 = '0;
    data_imag_6 = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk);
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h\n", s_rst_n, s_error_real, s_error_imag, s_data_real_0, s_data_real_1, s_data_real_2, s_data_real_3, s_data_real_4, s_data_real_5, s_data_real_6, s_data_imag_0, s_data_imag_1, s_data_imag_2, s_data_imag_3, s_data_imag_4, s_data_imag_5, s_data_imag_6);
      if (scan != 17) break;
      rst_n = s_rst_n[0];
      error_real = s_error_real;
      error_imag = s_error_imag;
      data_real[0] = s_data_real_0;
      data_real[1] = s_data_real_1;
      data_real[2] = s_data_real_2;
      data_real[3] = s_data_real_3;
      data_real[4] = s_data_real_4;
      data_real[5] = s_data_real_5;
      data_real[6] = s_data_real_6;
      data_imag[0] = s_data_imag_0;
      data_imag[1] = s_data_imag_1;
      data_imag[2] = s_data_imag_2;
      data_imag[3] = s_data_imag_3;
      data_imag[4] = s_data_imag_4;
      data_imag[5] = s_data_imag_5;
      data_imag[6] = s_data_imag_6;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h %h %h %h %h %h %h %h\n", e_coeff_real_0, e_coeff_real_1, e_coeff_real_2, e_coeff_real_3, e_coeff_real_4, e_coeff_real_5, e_coeff_real_6, e_coeff_imag_0, e_coeff_imag_1, e_coeff_imag_2, e_coeff_imag_3, e_coeff_imag_4, e_coeff_imag_5, e_coeff_imag_6);
      if (scan != 14) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (coeff_real_0 !== e_coeff_real_0 ||
          coeff_real_1 !== e_coeff_real_1 ||
          coeff_real_2 !== e_coeff_real_2 ||
          coeff_real_3 !== e_coeff_real_3 ||
          coeff_real_4 !== e_coeff_real_4 ||
          coeff_real_5 !== e_coeff_real_5 ||
          coeff_real_6 !== e_coeff_real_6 ||
          coeff_imag_0 !== e_coeff_imag_0 ||
          coeff_imag_1 !== e_coeff_imag_1 ||
          coeff_imag_2 !== e_coeff_imag_2 ||
          coeff_imag_3 !== e_coeff_imag_3 ||
          coeff_imag_4 !== e_coeff_imag_4 ||
          coeff_imag_5 !== e_coeff_imag_5 ||
          coeff_imag_6 !== e_coeff_imag_6) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(coeff_real_0=%h coeff_real_1=%h coeff_real_2=%h coeff_real_3=%h coeff_real_4=%h coeff_real_5=%h coeff_real_6=%h coeff_imag_0=%h coeff_imag_1=%h coeff_imag_2=%h coeff_imag_3=%h coeff_imag_4=%h coeff_imag_5=%h coeff_imag_6=%h) sc(e_coeff_real_0=%h e_coeff_real_1=%h e_coeff_real_2=%h e_coeff_real_3=%h e_coeff_real_4=%h e_coeff_real_5=%h e_coeff_real_6=%h e_coeff_imag_0=%h e_coeff_imag_1=%h e_coeff_imag_2=%h e_coeff_imag_3=%h e_coeff_imag_4=%h e_coeff_imag_5=%h e_coeff_imag_6=%h)", cycle, coeff_real_0, coeff_real_1, coeff_real_2, coeff_real_3, coeff_real_4, coeff_real_5, coeff_real_6, coeff_imag_0, coeff_imag_1, coeff_imag_2, coeff_imag_3, coeff_imag_4, coeff_imag_5, coeff_imag_6, e_coeff_real_0, e_coeff_real_1, e_coeff_real_2, e_coeff_real_3, e_coeff_real_4, e_coeff_real_5, e_coeff_real_6, e_coeff_imag_0, e_coeff_imag_1, e_coeff_imag_2, e_coeff_imag_3, e_coeff_imag_4, e_coeff_imag_5, e_coeff_imag_6);
      end
      cycle = cycle + 1;
    end

    $fclose(fd_stim);
    $fclose(fd_exp);
    $display("[rtl] compared %0d cycles, %0d mismatch(es)", cycle, mismatches);
    if (cycle == 0) begin
      $display("[rtl] COSIM FAIL: no stimulus consumed");
      $fatal(1);
    end
    if (mismatches == 0) begin
      $display("[rtl] COEFF_UPDATE COSIM PASS");
    end else begin
      $display("[rtl] COEFF_UPDATE COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #2000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
