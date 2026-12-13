// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_error_calc_cosim;
  localparam integer DATA_WIDTH = 16;

  reg [DATA_WIDTH-1:0] data_real;
  reg [DATA_WIDTH-1:0] data_imag;
  reg [DATA_WIDTH-1:0] desired_real;
  reg [DATA_WIDTH-1:0] desired_imag;
  wire [DATA_WIDTH-1:0] error_real;
  wire [DATA_WIDTH-1:0] error_imag;

  error_calc #(
    .DATA_WIDTH(DATA_WIDTH)
  ) dut (
    .data_real(data_real),
    .data_imag(data_imag),
    .desired_real(desired_real),
    .desired_imag(desired_imag),
    .error_real(error_real),
    .error_imag(error_imag)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [DATA_WIDTH-1:0] s_data_real;
  reg [DATA_WIDTH-1:0] s_data_imag;
  reg [DATA_WIDTH-1:0] s_desired_real;
  reg [DATA_WIDTH-1:0] s_desired_imag;
  reg [DATA_WIDTH-1:0] e_error_real;
  reg [DATA_WIDTH-1:0] e_error_imag;
  reg [2047:0] stim_file, exp_file;

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    data_real = '0;
    data_imag = '0;
    desired_real = '0;
    desired_imag = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      scan = $fscanf(fd_stim, "%h %h %h %h\n", s_data_real, s_data_imag, s_desired_real, s_desired_imag);
      if (scan != 4) break;
      data_real = s_data_real;
      data_imag = s_data_imag;
      desired_real = s_desired_real;
      desired_imag = s_desired_imag;

      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_error_real, e_error_imag);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (error_real !== e_error_real ||
          error_imag !== e_error_imag) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(error_real=%h error_imag=%h) sc(e_error_real=%h e_error_imag=%h)", cycle, error_real, error_imag, e_error_real, e_error_imag);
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
      $display("[rtl] ERROR_CALC COSIM PASS");
    end else begin
      $display("[rtl] ERROR_CALC COSIM FAIL");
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
