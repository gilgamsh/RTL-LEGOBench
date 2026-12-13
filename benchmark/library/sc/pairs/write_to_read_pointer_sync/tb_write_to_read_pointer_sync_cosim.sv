// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for write_to_read_pointer_sync.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_write_to_read_pointer_sync_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam p_addr_width = 4;

  reg  clk;
  reg  i_rd_rst_n;
  reg  [p_addr_width:0] i_wr_grey_addr;
  wire [p_addr_width:0] o_wr_ptr_sync;

  write_to_read_pointer_sync #(.p_addr_width(p_addr_width)) dut (
    .i_rd_clk(clk),
    .i_rd_rst_n(i_rd_rst_n),
    .i_wr_grey_addr(i_wr_grey_addr),
    .o_wr_ptr_sync(o_wr_ptr_sync)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst;
  reg [63:0]   s_grey;
  reg [63:0]   e_sync;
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
    i_rd_rst_n = 1'b0;
    i_wr_grey_addr = '0;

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
      scan = $fscanf(fd_stim, "%d %h\n", s_rst, s_grey);
      if (scan != 2) begin
        break;
      end
      i_rd_rst_n = s_rst[0];
      i_wr_grey_addr = s_grey[p_addr_width:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", e_sync);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_wr_ptr_sync !== e_sync[p_addr_width:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl=%h sc=%h", cycle, o_wr_ptr_sync,
                 e_sync[p_addr_width:0]);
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
      $display("[rtl] WRITE_TO_READ_POINTER_SYNC COSIM PASS");
    end else begin
      $display("[rtl] WRITE_TO_READ_POINTER_SYNC COSIM FAIL");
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
