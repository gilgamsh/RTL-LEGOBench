// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for areset_sync.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_areset_sync_cosim;
  // NOTE: keep these UNSIZED (no `integer`) so the parameter widths match the
  // RTL declaration exactly. Widening RST_POL changes the RTL behaviour (see
  // pair.json contract_deviations).
  localparam STAGES  = 2;
  localparam RST_POL = 1'b0;

  reg  clk;
  reg  i_rst_async;
  wire o_rst_sync;

  areset_sync #(.STAGES(STAGES), .RST_POL(RST_POL)) dut (
    .clk(clk),
    .i_rst_async(i_rst_async),
    .o_rst_sync(o_rst_sync)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst;
  reg [63:0]   e_rst;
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
    i_rst_async = 1'b0;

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
      scan = $fscanf(fd_stim, "%d\n", s_rst);
      if (scan != 1) begin
        break;
      end
      i_rst_async = s_rst[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d\n", e_rst);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_rst_sync !== e_rst[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl=%b sc=%b", cycle, o_rst_sync, e_rst[0]);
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
      $display("[rtl] ARESET_SYNC COSIM PASS");
    end else begin
      $display("[rtl] ARESET_SYNC COSIM FAIL");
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
