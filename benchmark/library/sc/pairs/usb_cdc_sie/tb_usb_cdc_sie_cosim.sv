// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_sie. The RTL file declares module `sie`,
// which instantiates phy_rx and phy_tx (both listed in pair.json.rtl).
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_sie_cosim;
  localparam IN_CTRL_MAXPACKETSIZE = 8;
  localparam IN_BULK_MAXPACKETSIZE = 8;
  localparam IN_INT_MAXPACKETSIZE  = 8;
  localparam IN_ISO_MAXPACKETSIZE  = 8;
  localparam BIT_SAMPLES           = 4;

  reg  clk_i;
  reg  rstn_i;
  reg  clk_gate_i;
  reg  usb_en_i;
  reg  usb_detach_i;
  reg  stall_i;
  reg  out_nak_i;
  reg  in_valid_i;
  reg  [7:0] in_data_i;
  reg  in_zlp_i;
  reg  in_nak_i;
  reg  [6:0] addr_i;
  reg  [15:0] in_bulk_endps_i;
  reg  [15:0] out_bulk_endps_i;
  reg  [15:0] in_int_endps_i;
  reg  [15:0] out_int_endps_i;
  reg  [15:0] in_iso_endps_i;
  reg  [15:0] out_iso_endps_i;
  reg  [15:0] in_toggle_reset_i;
  reg  [15:0] out_toggle_reset_i;
  reg  dp_rx_i;
  reg  dn_rx_i;

  wire [10:0] frame_o;
  wire bus_reset_o;
  wire [3:0] endp_o;
  wire [7:0] out_data_o;
  wire out_valid_o;
  wire out_err_o;
  wire setup_o;
  wire out_ready_o;
  wire in_req_o;
  wire in_ready_o;
  wire in_data_ack_o;
  wire dp_pu_o;
  wire tx_en_o;
  wire dp_tx_o;
  wire dn_tx_o;

  sie #(.IN_CTRL_MAXPACKETSIZE(IN_CTRL_MAXPACKETSIZE),
         .IN_BULK_MAXPACKETSIZE(IN_BULK_MAXPACKETSIZE),
         .IN_INT_MAXPACKETSIZE(IN_INT_MAXPACKETSIZE),
         .IN_ISO_MAXPACKETSIZE(IN_ISO_MAXPACKETSIZE),
         .BIT_SAMPLES(BIT_SAMPLES)) dut (
    .frame_o(frame_o),
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .bus_reset_o(bus_reset_o),
    .endp_o(endp_o),
    .stall_i(stall_i),
    .out_data_o(out_data_o),
    .out_valid_o(out_valid_o),
    .out_err_o(out_err_o),
    .setup_o(setup_o),
    .out_ready_o(out_ready_o),
    .out_nak_i(out_nak_i),
    .in_req_o(in_req_o),
    .in_ready_o(in_ready_o),
    .in_data_ack_o(in_data_ack_o),
    .in_valid_i(in_valid_i),
    .in_data_i(in_data_i),
    .in_zlp_i(in_zlp_i),
    .in_nak_i(in_nak_i),
    .usb_en_i(usb_en_i),
    .usb_detach_i(usb_detach_i),
    .addr_i(addr_i),
    .in_bulk_endps_i(in_bulk_endps_i),
    .out_bulk_endps_i(out_bulk_endps_i),
    .in_int_endps_i(in_int_endps_i),
    .out_int_endps_i(out_int_endps_i),
    .in_iso_endps_i(in_iso_endps_i),
    .out_iso_endps_i(out_iso_endps_i),
    .in_toggle_reset_i(in_toggle_reset_i),
    .out_toggle_reset_i(out_toggle_reset_i),
    .dp_pu_o(dp_pu_o),
    .tx_en_o(tx_en_o),
    .dp_tx_o(dp_tx_o),
    .dn_tx_o(dn_tx_o),
    .dp_rx_i(dp_rx_i),
    .dn_rx_i(dn_rx_i)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [2047:0] hdr;
  reg [63:0]   s_rst, s_gate, s_en, s_det, s_stall, s_onak, s_iv, s_id, s_zlp, s_inak;
  reg [63:0]   s_addr, s_ibulk, s_obulk, s_iint, s_oint, s_iiso, s_oiso, s_itog, s_otog;
  reg [63:0]   s_dp, s_dn;
  reg [63:0]   e_frame, e_breset, e_endp, e_odata, e_ovalid, e_oerr, e_setup;
  reg [63:0]   e_ordy, e_ireq, e_irdy, e_iack, e_dppu, e_txen, e_dptx, e_dntx;
  reg [2047:0] stim_file;
  reg [2047:0] exp_file;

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
    usb_en_i = 1'b1;
    usb_detach_i = 1'b0;
    stall_i = 1'b0;
    out_nak_i = 1'b0;
    in_valid_i = 1'b0;
    in_data_i = '0;
    in_zlp_i = 1'b0;
    in_nak_i = 1'b0;
    addr_i = '0;
    in_bulk_endps_i = '0;
    out_bulk_endps_i = '0;
    in_int_endps_i = '0;
    out_int_endps_i = '0;
    in_iso_endps_i = '0;
    out_iso_endps_i = '0;
    in_toggle_reset_i = '0;
    out_toggle_reset_i = '0;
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
      scan = $fscanf(fd_stim, "%d %d %d %d %d %d %d %h %d %d %h %h %h %h %h %h %h %h %h %d %d\n",
                     s_rst, s_gate, s_en, s_det, s_stall, s_onak, s_iv, s_id, s_zlp,
                     s_inak, s_addr, s_ibulk, s_obulk, s_iint, s_oint, s_iiso, s_oiso,
                     s_itog, s_otog, s_dp, s_dn);
      if (scan != 21) begin
        break;
      end
      rstn_i = s_rst[0];
      clk_gate_i = s_gate[0];
      usb_en_i = s_en[0];
      usb_detach_i = s_det[0];
      stall_i = s_stall[0];
      out_nak_i = s_onak[0];
      in_valid_i = s_iv[0];
      in_data_i = s_id[7:0];
      in_zlp_i = s_zlp[0];
      in_nak_i = s_inak[0];
      addr_i = s_addr[6:0];
      in_bulk_endps_i = s_ibulk[15:0];
      out_bulk_endps_i = s_obulk[15:0];
      in_int_endps_i = s_iint[15:0];
      out_int_endps_i = s_oint[15:0];
      in_iso_endps_i = s_iiso[15:0];
      out_iso_endps_i = s_oiso[15:0];
      in_toggle_reset_i = s_itog[15:0];
      out_toggle_reset_i = s_otog[15:0];
      dp_rx_i = s_dp[0];
      dn_rx_i = s_dn[0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%h %d %h %h %d %d %d %d %d %d %d %d %d %d %d\n",
                     e_frame, e_breset, e_endp, e_odata, e_ovalid, e_oerr, e_setup,
                     e_ordy, e_ireq, e_irdy, e_iack, e_dppu, e_txen, e_dptx, e_dntx);
      if (scan != 15) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (frame_o !== e_frame[10:0] || bus_reset_o !== e_breset[0] ||
          endp_o !== e_endp[3:0] || out_data_o !== e_odata[7:0] ||
          out_valid_o !== e_ovalid[0] || out_err_o !== e_oerr[0] ||
          setup_o !== e_setup[0] || out_ready_o !== e_ordy[0] ||
          in_req_o !== e_ireq[0] || in_ready_o !== e_irdy[0] ||
          in_data_ack_o !== e_iack[0] || dp_pu_o !== e_dppu[0] ||
          tx_en_o !== e_txen[0] || dp_tx_o !== e_dptx[0] || dn_tx_o !== e_dntx[0]) begin
        mismatches = mismatches + 1;
        if (mismatches < 12) begin
          $display("COSIM MISMATCH cycle %0d: rtl(fr=%h br=%b ep=%h od=%h ov=%b oe=%b su=%b or=%b irq=%b irdy=%b iack=%b pu=%b txen=%b dptx=%b dntx=%b) sc(fr=%h br=%b ep=%h od=%h ov=%b oe=%b su=%b or=%b irq=%b irdy=%b iack=%b pu=%b txen=%b dptx=%b dntx=%b)",
                   cycle, frame_o, bus_reset_o, endp_o, out_data_o, out_valid_o, out_err_o,
                   setup_o, out_ready_o, in_req_o, in_ready_o, in_data_ack_o, dp_pu_o,
                   tx_en_o, dp_tx_o, dn_tx_o,
                   e_frame[10:0], e_breset[0], e_endp[3:0], e_odata[7:0], e_ovalid[0],
                   e_oerr[0], e_setup[0], e_ordy[0], e_ireq[0], e_irdy[0], e_iack[0],
                   e_dppu[0], e_txen[0], e_dptx[0], e_dntx[0]);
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
      $display("[rtl] USB_CDC_SIE COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_SIE COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #200000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
