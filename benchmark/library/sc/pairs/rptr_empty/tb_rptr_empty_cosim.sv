// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for rptr_empty.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_rptr_empty_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam p_addr_width = 4;

  reg  clk;
  reg  i_rd_rst_n;
  reg  i_rd_en;
  reg  [p_addr_width:0] i_wr_ptr_sync;
  wire o_fifo_empty;
  wire [p_addr_width-1:0] o_rd_bin_addr;
  wire [p_addr_width:0] o_rd_grey_addr;

  rptr_empty #(.p_addr_width(p_addr_width)) dut (
    .i_rd_clk(clk),
    .i_rd_rst_n(i_rd_rst_n),
    .i_rd_en(i_rd_en),
    .i_wr_ptr_sync(i_wr_ptr_sync),
    .o_fifo_empty(o_fifo_empty),
    .o_rd_bin_addr(o_rd_bin_addr),
    .o_rd_grey_addr(o_rd_grey_addr)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst;
  reg [63:0]   s_en;
  reg [63:0]   s_wr_ptr;
  reg [63:0]   e_empty;
  reg [63:0]   e_bin;
  reg [63:0]   e_grey;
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
    i_rd_en = 1'b0;
    i_wr_ptr_sync = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h\n", s_rst, s_en, s_wr_ptr);
      if (scan != 3) begin
        break;
      end
      i_rd_rst_n = s_rst[0];
      i_rd_en = s_en[0];
      i_wr_ptr_sync = s_wr_ptr[p_addr_width:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %h %h\n", e_empty, e_bin, e_grey);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_fifo_empty !== e_empty[0] ||
          o_rd_bin_addr !== e_bin[p_addr_width-1:0] ||
          o_rd_grey_addr !== e_grey[p_addr_width:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(empty=%b bin=%h grey=%h) sc(empty=%b bin=%h grey=%h)",
                 cycle, o_fifo_empty, o_rd_bin_addr, o_rd_grey_addr, e_empty[0],
                 e_bin[p_addr_width-1:0], e_grey[p_addr_width:0]);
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
      $display("[rtl] RPTR_EMPTY COSIM PASS");
    end else begin
      $display("[rtl] RPTR_EMPTY COSIM FAIL");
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
