// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness for packet2emesh. The RTL file declares module
// packet2emesh_edma_0008, so that is what is instantiated here.
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_packet2emesh_cosim;
  localparam AW = 8;
  localparam PW = 3*AW + 8;

  reg  clk;
  reg  [PW-1:0] packet_in;
  wire write_in;
  wire [1:0] datamode_in;
  wire [4:0] ctrlmode_in;
  wire [AW-1:0] dstaddr_in;
  wire [AW-1:0] data_in;
  wire [AW-1:0] srcaddr_in;

  packet2emesh_edma_0008 #(.AW(AW), .PW(PW)) dut (
    .packet_in(packet_in),
    .write_in(write_in),
    .datamode_in(datamode_in),
    .ctrlmode_in(ctrlmode_in),
    .dstaddr_in(dstaddr_in),
    .data_in(data_in),
    .srcaddr_in(srcaddr_in)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   s_packet;
  reg [63:0]   e_write, e_dmode, e_cmode, e_dst, e_data, e_src;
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
    packet_in = '0;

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
      scan = $fscanf(fd_stim, "%h\n", s_packet);
      if (scan != 1) begin
        break;
      end
      packet_in = s_packet[PW-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %x %x %h %h %h\n", e_write, e_dmode, e_cmode, e_dst,
                     e_data, e_src);
      if (scan != 6) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (write_in !== e_write[0] || datamode_in !== e_dmode[1:0] ||
          ctrlmode_in !== e_cmode[4:0] || dstaddr_in !== e_dst[AW-1:0] ||
          data_in !== e_data[AW-1:0] || srcaddr_in !== e_src[AW-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(w=%b dm=%b cm=%b dst=%h data=%h src=%h) sc(w=%b dm=%b cm=%b dst=%h data=%h src=%h)",
                 cycle, write_in, datamode_in, ctrlmode_in, dstaddr_in, data_in,
                 srcaddr_in, e_write[0], e_dmode[1:0], e_cmode[4:0], e_dst[AW-1:0],
                 e_data[AW-1:0], e_src[AW-1:0]);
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
      $display("[rtl] PACKET2EMESH COSIM PASS");
    end else begin
      $display("[rtl] PACKET2EMESH COSIM FAIL");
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
