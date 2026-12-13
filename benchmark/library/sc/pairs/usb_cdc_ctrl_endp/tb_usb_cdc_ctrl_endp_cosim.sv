// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb_cdc_ctrl_endp. The RTL file declares module
// ctrl_endp and has no submodule dependencies. The parameters mirror
// usb_cdc_ctrl_endp_params.h.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb_cdc_ctrl_endp_cosim;
  localparam VENDORID                = 16'h1234;
  localparam PRODUCTID               = 16'hABCD;
  localparam CHANNELS                = 2;
  localparam CTRL_MAXPACKETSIZE      = 8;
  localparam IN_BULK_MAXPACKETSIZE   = 8;
  localparam OUT_BULK_MAXPACKETSIZE  = 8;

  reg         clk_i;
  reg         rstn_i;
  reg         clk_gate_i;
  reg         bus_reset_i;
  wire        configured_o;
  wire        usb_en_o;
  wire [6:0]  addr_o;
  wire        stall_o;
  wire [15:0] in_bulk_endps_o;
  wire [15:0] out_bulk_endps_o;
  wire [15:0] in_int_endps_o;
  wire [15:0] out_int_endps_o;
  wire [15:0] out_toggle_reset_o;
  wire [15:0] in_toggle_reset_o;
  wire [7:0]  in_data_o;
  wire        in_zlp_o;
  wire        in_valid_o;
  reg         in_req_i;
  reg         in_ready_i;
  reg         setup_i;
  reg         in_data_ack_i;
  reg  [7:0]  out_data_i;
  reg         out_valid_i;
  reg         out_err_i;
  reg         out_ready_i;

  ctrl_endp #(.VENDORID(VENDORID),
              .PRODUCTID(PRODUCTID),
              .CHANNELS(CHANNELS),
              .CTRL_MAXPACKETSIZE(CTRL_MAXPACKETSIZE),
              .IN_BULK_MAXPACKETSIZE(IN_BULK_MAXPACKETSIZE),
              .OUT_BULK_MAXPACKETSIZE(OUT_BULK_MAXPACKETSIZE)) dut (
    .clk_i(clk_i),
    .rstn_i(rstn_i),
    .clk_gate_i(clk_gate_i),
    .configured_o(configured_o),
    .bus_reset_i(bus_reset_i),
    .usb_en_o(usb_en_o),
    .addr_o(addr_o),
    .stall_o(stall_o),
    .in_bulk_endps_o(in_bulk_endps_o),
    .out_bulk_endps_o(out_bulk_endps_o),
    .in_int_endps_o(in_int_endps_o),
    .out_int_endps_o(out_int_endps_o),
    .out_toggle_reset_o(out_toggle_reset_o),
    .in_toggle_reset_o(in_toggle_reset_o),
    .in_data_o(in_data_o),
    .in_zlp_o(in_zlp_o),
    .in_valid_o(in_valid_o),
    .in_req_i(in_req_i),
    .in_ready_i(in_ready_i),
    .setup_i(setup_i),
    .in_data_ack_i(in_data_ack_i),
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
  reg [63:0]   s_rst, s_breset, s_gate, s_setup, s_irq, s_irdy, s_iack;
  reg [63:0]   s_ov, s_od, s_oe, s_ordy;
  reg [63:0]   e_conf, e_usb, e_addr, e_stall, e_idata, e_zlp, e_ivalid;
  reg [63:0]   e_itog, e_otog, e_ibulk, e_obulk, e_iint, e_oint;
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
    setup_i = 1'b0;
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
      scan = $fscanf(fd_stim, "%d %d %d %d %d %d %d %d %h %d %d\n",
                     s_rst, s_breset, s_gate, s_setup, s_irq, s_irdy, s_iack,
                     s_ov, s_od, s_oe, s_ordy);
      if (scan != 11) begin
        break;
      end
      rstn_i = s_rst[0];
      bus_reset_i = s_breset[0];
      clk_gate_i = s_gate[0];
      setup_i = s_setup[0];
      in_req_i = s_irq[0];
      in_ready_i = s_irdy[0];
      in_data_ack_i = s_iack[0];
      out_valid_i = s_ov[0];
      out_data_i = s_od[7:0];
      out_err_i = s_oe[0];
      out_ready_i = s_ordy[0];

      @(posedge clk_i);
      #1;

      scan = $fscanf(fd_exp, "%d %d %h %d %h %d %d %h %h %h %h %h %h\n",
                     e_conf, e_usb, e_addr, e_stall, e_idata, e_zlp, e_ivalid,
                     e_itog, e_otog, e_ibulk, e_obulk, e_iint, e_oint);
      if (scan != 13) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (configured_o !== e_conf[0] || usb_en_o !== e_usb[0] ||
          addr_o !== e_addr[6:0] || stall_o !== e_stall[0] ||
          in_data_o !== e_idata[7:0] || in_zlp_o !== e_zlp[0] ||
          in_valid_o !== e_ivalid[0] || in_toggle_reset_o !== e_itog[15:0] ||
          out_toggle_reset_o !== e_otog[15:0] ||
          in_bulk_endps_o !== e_ibulk[15:0] || out_bulk_endps_o !== e_obulk[15:0] ||
          in_int_endps_o !== e_iint[15:0] || out_int_endps_o !== e_oint[15:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(cfg=%b en=%b addr=%h stall=%b id=%h zlp=%b iv=%b itog=%h otog=%h) sc(cfg=%b en=%b addr=%h stall=%b id=%h zlp=%b iv=%b itog=%h otog=%h)",
                 cycle, configured_o, usb_en_o, addr_o, stall_o, in_data_o,
                 in_zlp_o, in_valid_o, in_toggle_reset_o, out_toggle_reset_o,
                 e_conf[0], e_usb[0], e_addr[6:0], e_stall[0], e_idata[7:0],
                 e_zlp[0], e_ivalid[0], e_itog[15:0], e_otog[15:0]);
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
      $display("[rtl] USB_CDC_CTRL_ENDP COSIM PASS");
    end else begin
      $display("[rtl] USB_CDC_CTRL_ENDP COSIM FAIL");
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
