// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_low_power_ctrl_cosim;
  localparam integer STATE_WIDTH = 2;

  reg clk;
  reg reset;
  reg [1-1:0] if_wakeup_i;
  reg [1-1:0] wr_fifo_full;
  reg [1-1:0] wr_fifo_empty;
  reg [1-1:0] wr_valid_i;
  reg [1-1:0] rd_valid_i;
  reg [1-1:0] wr_done_i;
  reg [1-1:0] qreqn_i;
  wire [1-1:0] wr_flush_o;
  wire [1-1:0] qacceptn_o;
  wire [1-1:0] qactive_o;
  wire [1-1:0] wr_fifo_push;
  wire [1-1:0] wr_fifo_pop;

  low_power_ctrl #(

  ) dut (
    .clk(clk),
    .reset(reset),
    .if_wakeup_i(if_wakeup_i),
    .wr_fifo_full(wr_fifo_full),
    .wr_fifo_empty(wr_fifo_empty),
    .wr_valid_i(wr_valid_i),
    .rd_valid_i(rd_valid_i),
    .wr_done_i(wr_done_i),
    .qreqn_i(qreqn_i),
    .wr_flush_o(wr_flush_o),
    .qacceptn_o(qacceptn_o),
    .qactive_o(qactive_o),
    .wr_fifo_push(wr_fifo_push),
    .wr_fifo_pop(wr_fifo_pop)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_reset;
  reg [1-1:0] s_if_wakeup_i;
  reg [1-1:0] s_wr_fifo_full;
  reg [1-1:0] s_wr_fifo_empty;
  reg [1-1:0] s_wr_valid_i;
  reg [1-1:0] s_rd_valid_i;
  reg [1-1:0] s_wr_done_i;
  reg [1-1:0] s_qreqn_i;
  reg [1-1:0] e_wr_flush_o;
  reg [1-1:0] e_qacceptn_o;
  reg [1-1:0] e_qactive_o;
  reg [1-1:0] e_wr_fifo_push;
  reg [1-1:0] e_wr_fifo_pop;
  reg [2047:0] stim_file, exp_file;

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
    if_wakeup_i = '0;
    wr_fifo_full = '0;
    wr_fifo_empty = '0;
    wr_valid_i = '0;
    rd_valid_i = '0;
    wr_done_i = '0;
    qreqn_i = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h\n", s_reset, s_if_wakeup_i, s_wr_fifo_full, s_wr_fifo_empty, s_wr_valid_i, s_rd_valid_i, s_wr_done_i, s_qreqn_i);
      if (scan != 8) break;
      reset = s_reset[0];
      if_wakeup_i = s_if_wakeup_i;
      wr_fifo_full = s_wr_fifo_full;
      wr_fifo_empty = s_wr_fifo_empty;
      wr_valid_i = s_wr_valid_i;
      rd_valid_i = s_rd_valid_i;
      wr_done_i = s_wr_done_i;
      qreqn_i = s_qreqn_i;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h\n", e_wr_flush_o, e_qacceptn_o, e_qactive_o, e_wr_fifo_push, e_wr_fifo_pop);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (wr_flush_o !== e_wr_flush_o ||
          qacceptn_o !== e_qacceptn_o ||
          qactive_o !== e_qactive_o ||
          wr_fifo_push !== e_wr_fifo_push ||
          wr_fifo_pop !== e_wr_fifo_pop) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(wr_flush_o=%h qacceptn_o=%h qactive_o=%h wr_fifo_push=%h wr_fifo_pop=%h) sc(e_wr_flush_o=%h e_qacceptn_o=%h e_qactive_o=%h e_wr_fifo_push=%h e_wr_fifo_pop=%h)", cycle, wr_flush_o, qacceptn_o, qactive_o, wr_fifo_push, wr_fifo_pop, e_wr_flush_o, e_qacceptn_o, e_qactive_o, e_wr_fifo_push, e_wr_fifo_pop);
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
      $display("[rtl] LOW_POWER_CTRL COSIM PASS");
    end else begin
      $display("[rtl] LOW_POWER_CTRL COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #2000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
