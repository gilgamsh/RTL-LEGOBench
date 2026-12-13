// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for `aes_ke`: drives the frozen RTL with the stimulus
// produced by the M_P companion and compares the 1920-bit expanded key, o_idle
// and o_done cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_aes_ke_cosim;
  localparam integer NBW_KEY = 256;
  localparam integer NBW_OUT = 1920;
  localparam integer WORDS   = 60;

  reg                clk;
  reg                rst_async_n;
  reg                i_start;
  reg  [NBW_KEY-1:0] i_key;
  wire               o_idle;
  wire               o_done;
  wire [NBW_OUT-1:0] o_expanded_key;

  aes_ke #(
    .NBW_KEY(NBW_KEY),
    .NBW_OUT(NBW_OUT)
  ) dut (
    .clk(clk),
    .rst_async_n(rst_async_n),
    .i_start(i_start),
    .i_key(i_key),
    .o_idle(o_idle),
    .o_done(o_done),
    .o_expanded_key(o_expanded_key)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  integer      word;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_start;
  reg [31:0]   stim_key_word;
  reg [255:0]  stim_key;
  reg [63:0]   exp_idle;
  reg [63:0]   exp_done;
  reg [31:0]   exp_word;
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
    i_start = 1'b0;
    i_key = '0;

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
      scan = $fscanf(fd_stim, "%d %d", stim_rst, stim_start);
      if (scan != 2) begin
        break;
      end
      stim_key = '0;
      for (word = 0; word < 8; word = word + 1) begin
        scan = $fscanf(fd_stim, " %h", stim_key_word);
        stim_key = (stim_key << 32) | stim_key_word;
      end
      scan = $fgets(hdr, fd_stim);
      rst_async_n = stim_rst[0];
      i_start = stim_start[0];
      i_key = stim_key;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %d", exp_idle, exp_done);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_idle !== exp_idle[0] || o_done !== exp_done[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(idle=%b done=%b) sc(idle=%b done=%b)",
                 cycle, o_idle, o_done, exp_idle[0], exp_done[0]);
      end
      for (word = 0; word < WORDS; word = word + 1) begin
        scan = $fscanf(fd_exp, " %h", exp_word);
        if (o_expanded_key[NBW_OUT-1-32*word -: 32] !== exp_word) begin
          mismatches = mismatches + 1;
          if (mismatches < 6) begin
            $display("COSIM MISMATCH cycle %0d word %0d: rtl=%08x sc=%08x", cycle, word,
                     o_expanded_key[NBW_OUT-1-32*word -: 32], exp_word);
          end
        end
      end
      scan = $fgets(hdr, fd_exp);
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
      $display("[rtl] AES_KE COSIM PASS");
    end else begin
      $display("[rtl] AES_KE COSIM FAIL");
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
