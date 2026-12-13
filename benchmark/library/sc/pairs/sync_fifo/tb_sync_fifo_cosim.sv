// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for sync_fifo.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_sync_fifo_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam DEPTH  = 8;
  localparam DATA_W = 8;

  reg  clk;
  reg  reset;
  reg  push_i;
  reg  [DATA_W-1:0] push_data_i;
  reg  pop_i;
  wire [DATA_W-1:0] pop_data_o;
  wire full_o;
  wire empty_o;

  sync_fifo #(.DEPTH(DEPTH), .DATA_W(DATA_W)) dut (
    .clk(clk),
    .reset(reset),
    .push_i(push_i),
    .push_data_i(push_data_i),
    .pop_i(pop_i),
    .pop_data_o(pop_data_o),
    .full_o(full_o),
    .empty_o(empty_o)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_reset;
  reg [63:0]   s_push;
  reg [63:0]   s_push_data;
  reg [63:0]   s_pop;
  reg [63:0]   e_data;
  reg [63:0]   e_full;
  reg [63:0]   e_empty;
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
    reset = 1'b0;
    push_i = 1'b0;
    push_data_i = '0;
    pop_i = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %h %d\n", s_reset, s_push, s_push_data, s_pop);
      if (scan != 4) begin
        break;
      end
      reset = s_reset[0];
      push_i = s_push[0];
      push_data_i = s_push_data[DATA_W-1:0];
      pop_i = s_pop[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d\n", e_data, e_full, e_empty);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (pop_data_o !== e_data[DATA_W-1:0] || full_o !== e_full[0] ||
          empty_o !== e_empty[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(data=%h full=%b empty=%b) sc(data=%h full=%b empty=%b)",
                 cycle, pop_data_o, full_o, empty_o, e_data[DATA_W-1:0], e_full[0], e_empty[0]);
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
      $display("[rtl] SYNC_FIFO COSIM PASS");
    end else begin
      $display("[rtl] SYNC_FIFO COSIM FAIL");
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
