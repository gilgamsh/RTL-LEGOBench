// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_bulk_endp. The RTL file declares module
// bulk_endp and instantiates in_fifo/out_fifo (both listed in pair.json.rtl).
// USE_APP_CLK is pinned to 0, so app_rstn is tied low inside the RTL.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_bulk_endp_cosim;
  localparam IN_BULK_MAXPACKETSIZE  = 8;
  localparam OUT_BULK_MAXPACKETSIZE = 8;
  localparam USE_APP_CLK            = 0;
  localparam APP_CLK_FREQ           = 12;

  reg  clk_i;
  reg  rstn_i;
  reg  clk_gate_i;
  reg  bus_reset_i;
  reg  app_clk_i;
  reg  [7:0] app_in_data_i;
  reg  app_in_valid_i;
  wire app_in_ready_o;
  reg  app_out_ready_i;
  wire [7:0] app_out_data_o;
  wire app_out_valid_o;
  wire [7:0] in_data_o;
  wire in_valid_o;
  reg  in_req_i;
  reg  in_ready_i;
  reg  in_data_ack_i;
  wire out_nak_o;
  reg  [7:0] out_data_i;
  reg  out_valid_i;
  reg  out_err_i;
  reg  out_ready_i;

  bulk_endp #(.IN_BULK_MAXPACKETSIZE(IN_BULK_MAXPACKETSIZE),
              .OUT_BULK_MAXPACKETSIZE(OUT_BULK_MAXPACKETSIZE),
              .USE_APP_CLK(USE_APP_CLK),
              .APP_CLK_FREQ(APP_CLK_FREQ)) dut (
    .app_clk_i(app_clk_i),
    .app_in_data_i(app_in_data_i),
    .app_in_valid_i(app_in_valid_i),
    .app_in_ready_o(app_in_ready_o),
    .app_out_data_o(app_out_data_o),
    .app_out_valid_o(app_out_valid_o),
    .app_out_ready_i(app_out_ready_i),
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .bus_reset_i(bus_reset_i),
    .in_data_o(in_data_o),
    .in_valid_o(in_valid_o),
    .in_req_i(in_req_i),
    .in_ready_i(in_ready_i),
    .in_data_ack_i(in_data_ack_i),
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
  reg [63:0]   s_rst, s_breset, s_gate, s_aiv, s_aid, s_irq, s_irdy, s_iack;
  reg [63:0]   s_ov, s_od, s_oe, s_ordy, s_aordy;
  reg [63:0]   e_idata, e_ivalid, e_iready, e_nak, e_odata, e_ovalid;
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
    bus_reset_i = 1'b0;
    app_clk_i = 1'b0;
    app_in_data_i = '0;
    app_in_valid_i = 1'b0;
    app_out_ready_i = 1'b0;
    in_req_i = 1'b0;
    in_ready_i = 1'b0;
    in_data_ack_i = 1'b0;
    out_data_i = '0;
    out_valid_i = 1'b0;
    out_err_i = 1'b0;
    out_ready_i = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %d %d %h %d %d %d %d %h %d %d %d\n",
                     s_rst, s_breset, s_gate, s_aiv, s_aid, s_irq, s_irdy, s_iack,
                     s_ov, s_od, s_oe, s_ordy, s_aordy);
      if (scan != 13) begin
        break;
      end
      rstn_i = s_rst[0];
      bus_reset_i = s_breset[0];
      clk_gate_i = s_gate[0];
      app_in_valid_i = s_aiv[0];
      app_in_data_i = s_aid[7:0];
      in_req_i = s_irq[0];
      in_ready_i = s_irdy[0];
      in_data_ack_i = s_iack[0];
      out_valid_i = s_ov[0];
      out_data_i = s_od[7:0];
      out_err_i = s_oe[0];
      out_ready_i = s_ordy[0];
      app_out_ready_i = s_aordy[0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d %d %h %d\n", e_idata, e_ivalid, e_iready,
                     e_nak, e_odata, e_ovalid);
      if (scan != 6) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (in_data_o !== e_idata[7:0] || in_valid_o !== e_ivalid[0] ||
          app_in_ready_o !== e_iready[0] || out_nak_o !== e_nak[0] ||
          app_out_data_o !== e_odata[7:0] || app_out_valid_o !== e_ovalid[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(id=%h iv=%b ir=%b nak=%b od=%h ov=%b) sc(id=%h iv=%b ir=%b nak=%b od=%h ov=%b)",
                 cycle, in_data_o, in_valid_o, app_in_ready_o, out_nak_o, app_out_data_o,
                 app_out_valid_o, e_idata[7:0], e_ivalid[0], e_iready[0], e_nak[0],
                 e_odata[7:0], e_ovalid[0]);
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
      $display("[rtl] USB_CDC_BULK_ENDP COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_BULK_ENDP COSIM FAIL");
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
