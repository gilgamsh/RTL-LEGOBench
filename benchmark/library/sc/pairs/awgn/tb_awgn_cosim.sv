// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_awgn_cosim;
  localparam integer DATA_WIDTH = 16;
  localparam integer LUT_SIZE = 16;

  reg [4-1:0] noise_index;
  reg [DATA_WIDTH-1:0] signal_in;
  reg [DATA_WIDTH-1:0] noise_scale;
  wire [DATA_WIDTH-1:0] signal_out;

  awgn #(
    .DATA_WIDTH(DATA_WIDTH),
    .LUT_SIZE(LUT_SIZE)
  ) dut (
    .noise_index(noise_index),
    .signal_in(signal_in),
    .noise_scale(noise_scale),
    .signal_out(signal_out)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [4-1:0] s_noise_index;
  reg [DATA_WIDTH-1:0] s_signal_in;
  reg [DATA_WIDTH-1:0] s_noise_scale;
  reg [DATA_WIDTH-1:0] e_signal_out;
  reg [2047:0] stim_file, exp_file;

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    noise_index = '0;
    signal_in = '0;
    noise_scale = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      scan = $fscanf(fd_stim, "%h %h %h\n", s_noise_index, s_signal_in, s_noise_scale);
      if (scan != 3) break;
      noise_index = s_noise_index;
      signal_in = s_signal_in;
      noise_scale = s_noise_scale;

      #1;

      scan = $fscanf(fd_exp, "%h\n", e_signal_out);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (signal_out !== e_signal_out) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(signal_out=%h) sc(e_signal_out=%h)", cycle, signal_out, e_signal_out);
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
      $display("[rtl] AWGN COSIM PASS");
    end else begin
      $display("[rtl] AWGN COSIM FAIL");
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
