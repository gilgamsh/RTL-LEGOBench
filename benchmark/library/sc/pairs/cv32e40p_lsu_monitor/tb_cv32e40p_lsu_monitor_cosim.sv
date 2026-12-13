// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for cv32e40p_lsu_monitor.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_cv32e40p_lsu_monitor_cosim;
  reg  clk;
  reg  rst_n;
  reg  data_req_ex_i;
  reg  data_we_ex_i;
  reg  data_misaligned_ex_i;
  reg  [5:0] data_atop_ex_i;
  reg  data_gnt_i;
  wire [15:0] store_count;
  wire [15:0] load_count;
  wire [15:0] misaligned_count;
  wire [15:0] atomic_count;
  wire [15:0] stall_count;

  cv32e40p_lsu_monitor dut (
    .clk(clk),
    .rst_n(rst_n),
    .data_req_ex_i(data_req_ex_i),
    .data_we_ex_i(data_we_ex_i),
    .data_misaligned_ex_i(data_misaligned_ex_i),
    .data_atop_ex_i(data_atop_ex_i),
    .data_gnt_i(data_gnt_i),
    .store_count(store_count),
    .load_count(load_count),
    .misaligned_count(misaligned_count),
    .atomic_count(atomic_count),
    .stall_count(stall_count)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_req, s_we, s_mis, s_atop, s_gnt;
  reg [63:0]   e_store, e_load, e_mis, e_atom, e_stall;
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
    rst_n = 1'b0;
    data_req_ex_i = 1'b0;
    data_we_ex_i = 1'b0;
    data_misaligned_ex_i = 1'b0;
    data_atop_ex_i = 6'b0;
    data_gnt_i = 1'b1;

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
      scan = $fscanf(fd_stim, "%d %d %d %d %h %d\n", s_rst, s_req, s_we, s_mis, s_atop,
                     s_gnt);
      if (scan != 6) begin
        break;
      end
      rst_n = s_rst[0];
      data_req_ex_i = s_req[0];
      data_we_ex_i = s_we[0];
      data_misaligned_ex_i = s_mis[0];
      data_atop_ex_i = s_atop[5:0];
      data_gnt_i = s_gnt[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h\n", e_store, e_load, e_mis, e_atom, e_stall);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (store_count !== e_store[15:0] || load_count !== e_load[15:0] ||
          misaligned_count !== e_mis[15:0] || atomic_count !== e_atom[15:0] ||
          stall_count !== e_stall[15:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(%h %h %h %h %h) sc(%h %h %h %h %h)",
                 cycle, store_count, load_count, misaligned_count, atomic_count,
                 stall_count, e_store[15:0], e_load[15:0], e_mis[15:0], e_atom[15:0],
                 e_stall[15:0]);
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
      $display("[rtl] CV32E40P_LSU_MONITOR COSIM PASS");
    end else begin
      $display("[rtl] CV32E40P_LSU_MONITOR COSIM FAIL");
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
