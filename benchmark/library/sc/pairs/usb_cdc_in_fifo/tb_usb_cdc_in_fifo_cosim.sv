// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_in_fifo. The RTL file declares module
// in_fifo; USE_APP_CLK is pinned to 0 (the `u_sync_data` branch), so app_clk_i
// and app_rstn_i are unused.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_in_fifo_cosim;
  localparam IN_MAXPACKETSIZE = 8;
  localparam USE_APP_CLK      = 0;
  localparam APP_CLK_FREQ     = 12;

  reg  clk_i;
  reg  rstn_i;
  reg  clk_gate_i;
  reg  app_clk_i;
  reg  app_rstn_i;
  reg  [7:0] app_in_data_i;
  reg  app_in_valid_i;
  wire app_in_ready_o;
  reg  in_req_i;
  reg  in_ready_i;
  reg  in_data_ack_i;
  wire in_empty_o;
  wire in_full_o;
  wire [7:0] in_data_o;
  wire in_valid_o;

  in_fifo #(.IN_MAXPACKETSIZE(IN_MAXPACKETSIZE),
            .USE_APP_CLK(USE_APP_CLK),
            .APP_CLK_FREQ(APP_CLK_FREQ)) dut (
    .app_clk_i(app_clk_i),
    .app_rstn_i(app_rstn_i),
    .app_in_data_i(app_in_data_i),
    .app_in_valid_i(app_in_valid_i),
    .app_in_ready_o(app_in_ready_o),
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .in_empty_o(in_empty_o),
    .in_full_o(in_full_o),
    .in_data_o(in_data_o),
    .in_valid_o(in_valid_o),
    .in_req_i(in_req_i),
    .in_ready_i(in_ready_i),
    .in_data_ack_i(in_data_ack_i)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_gate, s_av, s_ad, s_irq, s_irdy, s_iack;
  reg [63:0]   e_data, e_valid, e_full, e_empty, e_ready;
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
    app_in_data_i = '0;
    app_in_valid_i = 1'b0;
    in_req_i = 1'b0;
    in_ready_i = 1'b0;
    in_data_ack_i = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %d %h %d %d %d\n", s_rst, s_gate, s_av, s_ad,
                     s_irq, s_irdy, s_iack);
      if (scan != 7) begin
        break;
      end
      rstn_i = s_rst[0];
      clk_gate_i = s_gate[0];
      app_in_valid_i = s_av[0];
      app_in_data_i = s_ad[7:0];
      in_req_i = s_irq[0];
      in_ready_i = s_irdy[0];
      in_data_ack_i = s_iack[0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %d %d\n", e_data, e_valid, e_full, e_empty,
                     e_ready);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (in_data_o !== e_data[7:0] || in_valid_o !== e_valid[0] ||
          in_full_o !== e_full[0] || in_empty_o !== e_empty[0] ||
          app_in_ready_o !== e_ready[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(data=%h v=%b f=%b e=%b r=%b) sc(data=%h v=%b f=%b e=%b r=%b)",
                 cycle, in_data_o, in_valid_o, in_full_o, in_empty_o, app_in_ready_o,
                 e_data[7:0], e_valid[0], e_full[0], e_empty[0], e_ready[0]);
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
      $display("[rtl] USB_CDC_IN_FIFO COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_IN_FIFO COSIM FAIL");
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
