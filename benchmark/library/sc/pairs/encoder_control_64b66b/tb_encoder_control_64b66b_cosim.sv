// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for encoder_control_64b66b. The 66-bit output is
// compared as three fields (sync, type, 56-bit payload).
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_encoder_control_64b66b_cosim;
  reg  clk_in;
  reg  rst_in;
  reg  [63:0] encoder_data_in;
  reg  [7:0]  encoder_control_in;
  wire [65:0] encoder_data_out;

  encoder_control_64b66b dut (
    .clk_in(clk_in),
    .rst_in(rst_in),
    .encoder_data_in(encoder_data_in),
    .encoder_control_in(encoder_control_in),
    .encoder_data_out(encoder_data_out)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_data, s_ctrl, e_sync, e_type, e_words;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

  initial begin
    clk_in = 1'b0;
    forever #5 clk_in = ~clk_in;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    rst_in = 1'b0;
    encoder_data_in = '0;
    encoder_control_in = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk_in);
      scan = $fscanf(fd_stim, "%d %h %h\n", s_rst, s_data, s_ctrl);
      if (scan != 3) begin
        break;
      end
      rst_in = s_rst[0];
      encoder_data_in = s_data[63:0];
      encoder_control_in = s_ctrl[7:0];

      @(posedge clk_in);
      #1;

      scan = $fscanf(fd_exp, "%x %x %h\n", e_sync, e_type, e_words);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (encoder_data_out[65:64] !== e_sync[1:0] ||
          encoder_data_out[63:56] !== e_type[7:0] ||
          encoder_data_out[55:0] !== e_words[55:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(sync=%b type=%h words=%h) sc(sync=%b type=%h words=%h)",
                 cycle, encoder_data_out[65:64], encoder_data_out[63:56],
                 encoder_data_out[55:0], e_sync[1:0], e_type[7:0], e_words[55:0]);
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
      $display("[rtl] ENCODER_CONTROL_64B66B COSIM PASS");
    end else begin
      $display("[rtl] ENCODER_CONTROL_64B66B COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #500000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
