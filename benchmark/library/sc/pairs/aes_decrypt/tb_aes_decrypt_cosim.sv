// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for `aes_decrypt`: drives the frozen RTL with the
// stimulus produced by the M_P companion and compares o_done and the 128-bit
// ciphertext cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_aes_decrypt_cosim;
  localparam integer NBW_KEY  = 256;
  localparam integer NBW_DATA = 128;

  reg                 clk;
  reg                 rst_async_n;
  reg                 i_update_key;
  reg  [NBW_KEY-1:0]  i_key;
  reg                 i_start;
  reg  [NBW_DATA-1:0] i_data;
  wire                o_done;
  wire [NBW_DATA-1:0] o_data;

  aes_decrypt #(
    .NBW_KEY(NBW_KEY),
    .NBW_DATA(NBW_DATA)
  ) dut (
    .clk(clk),
    .rst_async_n(rst_async_n),
    .i_update_key(i_update_key),
    .i_key(i_key),
    .i_start(i_start),
    .i_data(i_data),
    .o_done(o_done),
    .o_data(o_data)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  integer      i;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_update;
  reg [63:0]   stim_start;
  reg [31:0]   stim_word;
  reg [255:0]  stim_key;
  reg [127:0]  stim_data;
  reg [63:0]   exp_done;
  reg [31:0]   exp_word;
  reg [127:0]  exp_data;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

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
    rst_async_n = 1'b0;
    i_update_key = 1'b0;
    i_start = 1'b0;
    i_key = '0;
    i_data = '0;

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
      scan = $fscanf(fd_stim, "%d %d %d", stim_rst, stim_update, stim_start);
      if (scan != 3) begin
        break;
      end
      stim_key = '0;
      for (i = 0; i < 8; i = i + 1) begin
        scan = $fscanf(fd_stim, " %h", stim_word);
        stim_key = (stim_key << 32) | stim_word;
      end
      stim_data = '0;
      for (i = 0; i < 4; i = i + 1) begin
        scan = $fscanf(fd_stim, " %h", stim_word);
        stim_data = (stim_data << 32) | stim_word;
      end
      scan = $fgets(hdr, fd_stim);

      rst_async_n = stim_rst[0];
      i_update_key = stim_update[0];
      i_start = stim_start[0];
      i_key = stim_key;
      i_data = stim_data;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d", exp_done);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      exp_data = '0;
      for (i = 0; i < 4; i = i + 1) begin
        scan = $fscanf(fd_exp, " %h", exp_word);
        exp_data = (exp_data << 32) | exp_word;
      end
      scan = $fgets(hdr, fd_exp);

      if (o_done !== exp_done[0] || o_data !== exp_data) begin
        mismatches = mismatches + 1;
        if (mismatches < 6) begin
          $display("COSIM MISMATCH cycle %0d: rtl(done=%b data=%h) sc(done=%b data=%h)",
                   cycle, o_done, o_data, exp_done[0], exp_data);
        end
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
      $display("[rtl] AES_DECRYPT COSIM PASS");
    end else begin
      $display("[rtl] AES_DECRYPT COSIM FAIL");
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
