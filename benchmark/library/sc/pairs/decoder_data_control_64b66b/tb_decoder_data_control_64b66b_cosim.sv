// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for decoder_data_control_64b66b. The 66-bit input is
// assembled from three stimulus fields.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_decoder_data_control_64b66b_cosim;
  reg  clk_in;
  reg  rst_in;
  reg  decoder_data_valid_in;
  reg  [65:0] decoder_data_in;
  wire [63:0] decoder_data_out;
  wire [7:0]  decoder_control_out;
  wire sync_error;
  wire decoder_error_out;

  decoder_data_control_64b66b dut (
    .clk_in(clk_in),
    .rst_in(rst_in),
    .decoder_data_valid_in(decoder_data_valid_in),
    .decoder_data_in(decoder_data_in),
    .decoder_data_out(decoder_data_out),
    .decoder_control_out(decoder_control_out),
    .sync_error(sync_error),
    .decoder_error_out(decoder_error_out)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_valid, s_sync, s_type, s_payload;
  reg [63:0]   e_data, e_control, e_sync_err, e_err;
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
    decoder_data_valid_in = 1'b0;
    decoder_data_in = '0;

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
      scan = $fscanf(fd_stim, "%d %d %x %h %h\n", s_rst, s_valid, s_sync, s_type, s_payload);
      if (scan != 5) begin
        break;
      end
      rst_in = s_rst[0];
      decoder_data_valid_in = s_valid[0];
      decoder_data_in = {s_sync[1:0], s_type[7:0], s_payload[55:0]};

      @(posedge clk_in);
      #1;

      scan = $fscanf(fd_exp, "%h %h %d %d\n", e_data, e_control, e_sync_err, e_err);
      if (scan != 4) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (decoder_data_out !== e_data[63:0] || decoder_control_out !== e_control[7:0] ||
          sync_error !== e_sync_err[0] || decoder_error_out !== e_err[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(data=%h ctrl=%h sync=%b err=%b) sc(data=%h ctrl=%h sync=%b err=%b)",
                 cycle, decoder_data_out, decoder_control_out, sync_error,
                 decoder_error_out, e_data[63:0], e_control[7:0], e_sync_err[0], e_err[0]);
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
      $display("[rtl] DECODER_DATA_CONTROL_64B66B COSIM PASS");
    end else begin
      $display("[rtl] DECODER_DATA_CONTROL_64B66B COSIM FAIL");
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
