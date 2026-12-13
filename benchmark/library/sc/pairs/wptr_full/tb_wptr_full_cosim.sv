// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for wptr_full.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_wptr_full_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam p_addr_width = 4;

  reg  clk;
  reg  i_wr_rst_n;
  reg  i_wr_en;
  reg  [p_addr_width:0] i_rd_ptr_sync;
  wire o_fifo_full;
  wire [p_addr_width-1:0] o_wr_bin_addr;
  wire [p_addr_width:0] o_wr_grey_addr;

  wptr_full #(.p_addr_width(p_addr_width)) dut (
    .i_wr_clk(clk),
    .i_wr_rst_n(i_wr_rst_n),
    .i_wr_en(i_wr_en),
    .i_rd_ptr_sync(i_rd_ptr_sync),
    .o_fifo_full(o_fifo_full),
    .o_wr_bin_addr(o_wr_bin_addr),
    .o_wr_grey_addr(o_wr_grey_addr)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst;
  reg [63:0]   s_en;
  reg [63:0]   s_rd_ptr;
  reg [63:0]   e_full;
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
    i_wr_rst_n = 1'b0;
    i_wr_en = 1'b0;
    i_rd_ptr_sync = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h\n", s_rst, s_en, s_rd_ptr);
      if (scan != 3) begin
        break;
      end
      i_wr_rst_n = s_rst[0];
      i_wr_en = s_en[0];
      i_rd_ptr_sync = s_rd_ptr[p_addr_width:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %h %h\n", e_full, e_bin, e_grey);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_fifo_full !== e_full[0] ||
          o_wr_bin_addr !== e_bin[p_addr_width-1:0] ||
          o_wr_grey_addr !== e_grey[p_addr_width:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(full=%b bin=%h grey=%h) sc(full=%b bin=%h grey=%h)",
                 cycle, o_fifo_full, o_wr_bin_addr, o_wr_grey_addr, e_full[0],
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
      $display("[rtl] WPTR_FULL COSIM PASS");
    end else begin
      $display("[rtl] WPTR_FULL COSIM FAIL");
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
