// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_phy_rx. The RTL file declares module
// phy_rx.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_phy_rx_cosim;
  reg        clk_i;
  reg        rstn_i;
  reg        clk_gate_i;
  reg        rx_en_i;
  reg        usb_detach_i;
  reg        dp_rx_i;
  reg        dn_rx_i;
  wire [7:0] rx_data_o;
  wire       rx_valid_o;
  wire       rx_err_o;
  wire       bus_reset_o;
  wire       rx_ready_o;
  wire       dp_pu_o;

  phy_rx #(.BIT_SAMPLES(4)) dut (
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .rx_en_i(rx_en_i),
    .usb_detach_i(usb_detach_i),
    .dp_rx_i(dp_rx_i),
    .dn_rx_i(dn_rx_i),
    .rx_data_o(rx_data_o),
    .rx_valid_o(rx_valid_o),
    .rx_err_o(rx_err_o),
    .bus_reset_o(bus_reset_o),
    .rx_ready_o(rx_ready_o),
    .dp_pu_o(dp_pu_o)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_gate, s_rxen, s_det, s_dp, s_dn;
  reg [63:0]   e_data, e_valid, e_err, e_reset, e_ready, e_pu;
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
    rx_en_i = 1'b0;
    usb_detach_i = 1'b0;
    dp_rx_i = 1'b1;
    dn_rx_i = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %d %d %d %d\n", s_rst, s_gate, s_rxen, s_det,
                     s_dp, s_dn);
      if (scan != 6) begin
        break;
      end
      rstn_i = s_rst[0];
      clk_gate_i = s_gate[0];
      rx_en_i = s_rxen[0];
      usb_detach_i = s_det[0];
      dp_rx_i = s_dp[0];
      dn_rx_i = s_dn[0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %d %d %d\n", e_data, e_valid, e_err, e_reset,
                     e_ready, e_pu);
      if (scan != 6) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (rx_data_o !== e_data[7:0] || rx_valid_o !== e_valid[0] || rx_err_o !== e_err[0] ||
          bus_reset_o !== e_reset[0] || rx_ready_o !== e_ready[0] || dp_pu_o !== e_pu[0]) begin
        mismatches = mismatches + 1;
        if (mismatches <= 20) begin
          $display("COSIM MISMATCH cycle %0d: rtl(data=%02h v=%b e=%b br=%b rdy=%b pu=%b) sc(data=%02h v=%b e=%b br=%b rdy=%b pu=%b)",
                   cycle, rx_data_o, rx_valid_o, rx_err_o, bus_reset_o, rx_ready_o, dp_pu_o,
                   e_data[7:0], e_valid[0], e_err[0], e_reset[0], e_ready[0], e_pu[0]);
        end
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
      $display("[rtl] USB_CDC_PHY_RX COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_PHY_RX COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #100000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
