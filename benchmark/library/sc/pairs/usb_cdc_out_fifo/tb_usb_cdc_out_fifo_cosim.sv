// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_out_fifo. The RTL file declares module
// out_fifo; USE_APP_CLK is pinned to 0 (the `u_sync_data` branch).
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_out_fifo_cosim;
  localparam OUT_MAXPACKETSIZE = 8;
  localparam USE_APP_CLK       = 0;
  localparam APP_CLK_FREQ      = 12;

  reg  clk_i;
  reg  rstn_i;
  reg  clk_gate_i;
  reg  app_clk_i;
  reg  app_rstn_i;
  reg  [7:0] out_data_i;
  reg  out_valid_i;
  reg  out_err_i;
  reg  out_ready_i;
  reg  app_out_ready_i;
  wire [7:0] app_out_data_o;
  wire app_out_valid_o;
  wire out_empty_o;
  wire out_full_o;
  wire out_nak_o;

  out_fifo #(.OUT_MAXPACKETSIZE(OUT_MAXPACKETSIZE),
             .USE_APP_CLK(USE_APP_CLK),
             .APP_CLK_FREQ(APP_CLK_FREQ)) dut (
    .app_clk_i(app_clk_i),
    .app_rstn_i(app_rstn_i),
    .app_out_data_o(app_out_data_o),
    .app_out_valid_o(app_out_valid_o),
    .app_out_ready_i(app_out_ready_i),
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .out_empty_o(out_empty_o),
    .out_full_o(out_full_o),
    .out_nak_o(out_nak_o),
    .out_data_i(out_data_i),
    .out_valid_i(out_valid_i),
    .out_err_i(out_err_i),
    .out_ready_i(out_ready_i)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_gate, s_ov, s_od, s_oe, s_ordy, s_ardy;
  reg [63:0]   e_data, e_valid, e_full, e_empty, e_nak;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

  initial begin
    clk_i = 1'b0;
    forever #5 clk_i = ~clk_i;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    rstn_i = 1'b0;
    clk_gate_i = 1'b0;
    app_clk_i = 1'b0;
    app_rstn_i = 1'b1;
    out_data_i = '0;
    out_valid_i = 1'b0;
    out_err_i = 1'b0;
    out_ready_i = 1'b0;
    app_out_ready_i = 1'b0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk_i);
      scan = $fscanf(fd_stim, "%d %d %d %h %d %d %d\n", s_rst, s_gate, s_ov, s_od,
                     s_oe, s_ordy, s_ardy);
      if (scan != 7) begin
        break;
      end
      rstn_i = s_rst[0];
      clk_gate_i = s_gate[0];
      out_valid_i = s_ov[0];
      out_data_i = s_od[7:0];
      out_err_i = s_oe[0];
      out_ready_i = s_ordy[0];
      app_out_ready_i = s_ardy[0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %d %d\n", e_data, e_valid, e_full, e_empty,
                     e_nak);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (app_out_data_o !== e_data[7:0] || app_out_valid_o !== e_valid[0] ||
          out_full_o !== e_full[0] || out_empty_o !== e_empty[0] ||
          out_nak_o !== e_nak[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(d=%h v=%b f=%b e=%b n=%b) sc(d=%h v=%b f=%b e=%b n=%b)",
                 cycle, app_out_data_o, app_out_valid_o, out_full_o, out_empty_o, out_nak_o,
                 e_data[7:0], e_valid[0], e_full[0], e_empty[0], e_nak[0]);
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
      $display("[rtl] USB_CDC_OUT_FIFO COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_OUT_FIFO COSIM FAIL");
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
