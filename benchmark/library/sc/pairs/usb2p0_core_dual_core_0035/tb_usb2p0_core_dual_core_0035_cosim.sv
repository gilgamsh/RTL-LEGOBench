// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for usb2p0_core_dual_core_0035. The frozen file
// is a library of avakar/usbcorev modules; the pair covers `usb_recv`, which
// pulls in multisample3, multisample5, usb_clk_recovery, nrzi_decode,
// usb_bit_destuff, usb_reset_detect, usb_sync_detect, usb_recv_sm, usb_crc5
// and usb_crc16 from the same file.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_usb2p0_core_dual_core_0035_cosim;
  reg        clk_48;
  reg        rst_n;
  reg        rx_j;
  reg        rx_se0;
  wire       short_idle;
  wire       usb_rst;
  wire [3:0] xpid;
  wire [7:0] xdata;
  wire       xpacket;
  wire       xdatastrobe;
  wire       xcrc5_ok;
  wire       xcrc16_ok;

  usb_recv dut (
    .rst_n(rst_n),
    .clk_48(clk_48),
    .rx_j(rx_j),
    .rx_se0(rx_se0),
    .short_idle(short_idle),
    .usb_rst(usb_rst),
    .xpid(xpid),
    .xdata(xdata),
    .xpacket(xpacket),
    .xdatastrobe(xdatastrobe),
    .xcrc5_ok(xcrc5_ok),
    .xcrc16_ok(xcrc16_ok)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_rst, s_j, s_se0;
  reg [63:0]   e_pid, e_data, e_packet, e_strobe, e_c5, e_c16, e_idle, e_rst;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

  initial begin
    clk_48 = 1'b0;
    forever #5 clk_48 = ~clk_48;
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
    rx_j = 1'b1;
    rx_se0 = 1'b0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk_48);
      scan = $fscanf(fd_stim, "%d %d %d\n", s_rst, s_j, s_se0);
      if (scan != 3) begin
        break;
      end
      rst_n = s_rst[0];
      rx_j = s_j[0];
      rx_se0 = s_se0[0];

      @(posedge clk_48);
      #1;

      scan = $fscanf(fd_exp, "%h %h %d %d %d %d %d %d\n", e_pid, e_data, e_packet,
                     e_strobe, e_c5, e_c16, e_idle, e_rst);
      if (scan != 8) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (xpid !== e_pid[3:0] || xdata !== e_data[7:0] || xpacket !== e_packet[0] ||
          xdatastrobe !== e_strobe[0] || xcrc5_ok !== e_c5[0] ||
          xcrc16_ok !== e_c16[0] || short_idle !== e_idle[0] || usb_rst !== e_rst[0]) begin
        mismatches = mismatches + 1;
        if (mismatches <= 20) begin
          $display("COSIM MISMATCH cycle %0d: rtl(pid=%x data=%02x pkt=%b strb=%b c5=%b c16=%b idle=%b rst=%b) sc(pid=%x data=%02x pkt=%b strb=%b c5=%b c16=%b idle=%b rst=%b)",
                   cycle, xpid, xdata, xpacket, xdatastrobe, xcrc5_ok, xcrc16_ok,
                   short_idle, usb_rst, e_pid[3:0], e_data[7:0], e_packet[0], e_strobe[0],
                   e_c5[0], e_c16[0], e_idle[0], e_rst[0]);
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
      $display("[rtl] USB2P0_CORE_DUAL_CORE COSIM PASS");
    end else begin
      $display("[rtl] USB2P0_CORE_DUAL_CORE COSIM FAIL");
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
