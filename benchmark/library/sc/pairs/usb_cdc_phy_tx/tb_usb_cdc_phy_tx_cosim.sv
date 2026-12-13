// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_phy_tx. The RTL file declares module
// phy_tx.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_phy_tx_cosim;
  reg  clk_i;
  reg  rstn_i;
  reg  clk_gate_i;
  reg  tx_valid_i;
  reg  [7:0] tx_data_i;
  wire tx_en_o;
  wire dp_tx_o;
  wire dn_tx_o;
  wire tx_ready_o;

  phy_tx dut (
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .tx_valid_i(tx_valid_i),
    .tx_data_i(tx_data_i),
    .tx_en_o(tx_en_o),
    .dp_tx_o(dp_tx_o),
    .dn_tx_o(dn_tx_o),
    .tx_ready_o(tx_ready_o)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_gate, s_valid, s_data;
  reg [63:0]   e_en, e_dp, e_dn, e_ready;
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
    tx_valid_i = 1'b0;
    tx_data_i = '0;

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
      scan = $fscanf(fd_stim, "%d %d %d %h\n", s_rst, s_gate, s_valid, s_data);
      if (scan != 4) begin
        break;
      end
      rstn_i = s_rst[0];
      clk_gate_i = s_gate[0];
      tx_valid_i = s_valid[0];
      tx_data_i = s_data[7:0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%d %d %d %d\n", e_en, e_dp, e_dn, e_ready);
      if (scan != 4) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (tx_en_o !== e_en[0] || dp_tx_o !== e_dp[0] || dn_tx_o !== e_dn[0] ||
          tx_ready_o !== e_ready[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(en=%b dp=%b dn=%b rdy=%b) sc(en=%b dp=%b dn=%b rdy=%b)",
                 cycle, tx_en_o, dp_tx_o, dn_tx_o, tx_ready_o, e_en[0], e_dp[0], e_dn[0],
                 e_ready[0]);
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
      $display("[rtl] USB_CDC_PHY_TX COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_PHY_TX COSIM FAIL");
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
