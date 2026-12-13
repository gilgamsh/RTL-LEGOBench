// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for emesh2packet. The RTL file declares module
// emesh2packet_edma_0008, so that is what is instantiated here.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_emesh2packet_cosim;
  localparam AW = 8;
  localparam PW = 3*AW + 8;

  reg  clk;
  reg  write_out;
  reg  [1:0] datamode_out;
  reg  [4:0] ctrlmode_out;
  reg  [AW-1:0] dstaddr_out;
  reg  [AW-1:0] data_out;
  reg  [AW-1:0] srcaddr_out;
  wire [PW-1:0] packet_out;

  emesh2packet_edma_0008 #(.AW(AW), .PW(PW)) dut (
    .write_out(write_out),
    .datamode_out(datamode_out),
    .ctrlmode_out(ctrlmode_out),
    .dstaddr_out(dstaddr_out),
    .data_out(data_out),
    .srcaddr_out(srcaddr_out),
    .packet_out(packet_out)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_write, s_dmode, s_cmode, s_dst, s_data, s_src;
  reg [63:0]   e_packet;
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
    write_out = 1'b0;
    datamode_out = 2'b00;
    ctrlmode_out = 5'b0;
    dstaddr_out = '0;
    data_out = '0;
    srcaddr_out = '0;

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
      scan = $fscanf(fd_stim, "%d %x %x %h %h %h\n", s_write, s_dmode, s_cmode, s_dst,
                     s_data, s_src);
      if (scan != 6) begin
        break;
      end
      write_out = s_write[0];
      datamode_out = s_dmode[1:0];
      ctrlmode_out = s_cmode[4:0];
      dstaddr_out = s_dst[AW-1:0];
      data_out = s_data[AW-1:0];
      srcaddr_out = s_src[AW-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", e_packet);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (packet_out !== e_packet[PW-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl=%h sc=%h", cycle, packet_out,
                 e_packet[PW-1:0]);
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
      $display("[rtl] EMESH2PACKET COSIM PASS");
    end else begin
      $display("[rtl] EMESH2PACKET COSIM FAIL");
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
