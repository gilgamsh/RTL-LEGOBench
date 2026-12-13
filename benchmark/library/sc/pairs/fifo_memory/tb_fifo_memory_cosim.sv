// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for fifo_memory.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// The RTL read register r_rd_data has no reset, so its value is X until the
// first read completes. COMPARE_FROM is the first cycle whose expectation is a
// defined word; earlier cycles are consumed but not compared.
`timescale 1ns/1ps

module tb_fifo_memory_cosim;
  // Keep these UNSIZED so the parameter widths match the RTL declaration.
  localparam p_data_width = 32;
  localparam p_addr_width = 16;
  localparam integer COMPARE_FROM = 6;

  reg  clk;
  reg  i_wr_clk_en;
  reg  i_wr_full;
  reg  [p_addr_width-1:0] i_wr_addr;
  reg  [p_data_width-1:0] i_wr_data;
  reg  i_rd_clk_en;
  reg  [p_addr_width-1:0] i_rd_addr;
  wire [p_data_width-1:0] o_rd_data;

  fifo_memory #(.p_data_width(p_data_width), .p_addr_width(p_addr_width)) dut (
    .i_wr_clk(clk),
    .i_wr_clk_en(i_wr_clk_en),
    .i_wr_addr(i_wr_addr),
    .i_wr_data(i_wr_data),
    .i_wr_full(i_wr_full),
    .i_rd_clk(clk),
    .i_rd_clk_en(i_rd_clk_en),
    .i_rd_addr(i_rd_addr),
    .o_rd_data(o_rd_data)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      compared;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_wr_en;
  reg [63:0]   s_wr_full;
  reg [63:0]   s_wr_addr;
  reg [63:0]   s_wr_data;
  reg [63:0]   s_rd_en;
  reg [63:0]   s_rd_addr;
  reg [63:0]   e_data;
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
    compared = 0;
    mismatches = 0;
    i_wr_clk_en = 1'b0;
    i_wr_full = 1'b0;
    i_wr_addr = '0;
    i_wr_data = '0;
    i_rd_clk_en = 1'b0;
    i_rd_addr = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h %h %d %h\n", s_wr_en, s_wr_full, s_wr_addr,
                     s_wr_data, s_rd_en, s_rd_addr);
      if (scan != 6) begin
        break;
      end
      i_wr_clk_en = s_wr_en[0];
      i_wr_full = s_wr_full[0];
      i_wr_addr = s_wr_addr[p_addr_width-1:0];
      i_wr_data = s_wr_data[p_data_width-1:0];
      i_rd_clk_en = s_rd_en[0];
      i_rd_addr = s_rd_addr[p_addr_width-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", e_data);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (cycle >= COMPARE_FROM) begin
        compared = compared + 1;
        if (o_rd_data !== e_data[p_data_width-1:0]) begin
          mismatches = mismatches + 1;
          $display("COSIM MISMATCH cycle %0d: rtl=%h sc=%h", cycle, o_rd_data,
                   e_data[p_data_width-1:0]);
        end
      end
      cycle = cycle + 1;
    end

    $fclose(fd_stim);
    $fclose(fd_exp);
    $display("[rtl] compared %0d cycles, %0d mismatch(es)", compared, mismatches);
    if (compared == 0) begin
      $display("[rtl] COSIM FAIL: no stimulus consumed");
      $fatal(1);
    end
    if (mismatches == 0) begin
      $display("[rtl] FIFO_MEMORY COSIM PASS");
    end else begin
      $display("[rtl] FIFO_MEMORY COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #5000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
