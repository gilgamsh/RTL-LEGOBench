// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_edma_dp_cosim;
  localparam integer AW = 32;
  localparam integer PW = 3*AW+8;
  localparam integer PW_HIGH = PW-64;

  reg clk;
  reg nreset;
  reg [1-1:0] master_active;
  reg [1-1:0] update2d;
  reg [2-1:0] datamode;
  reg [5-1:0] ctrlmode;
  reg [32-1:0] stride_reg;
  reg [32-1:0] count_reg;
  reg [16-1:0] inner_count_reload;
  reg [AW-1:0] srcaddr_reg;
  reg [AW-1:0] dstaddr_reg;
  reg [1-1:0] access_in;
  reg [64-1:0] packet_in_lo;
  reg [PW_HIGH-1:0] packet_in_hi;
  reg [1-1:0] wait_in;
  wire [32-1:0] count;
  wire [AW-1:0] srcaddr;
  wire [AW-1:0] dstaddr;
  wire [1-1:0] wait_out;
  wire [1-1:0] access_out;
  wire [64-1:0] packet_out_lo;
  wire [PW_HIGH-1:0] packet_out_hi;
  reg [PW-1:0] packet_in;
  wire [PW-1:0] packet_out;
  assign packet_out_lo = packet_out[63:0];
  assign packet_out_hi = packet_out[PW-1:64];

  edma_dp_edma_0008 #(
    .AW(AW)
  ) dut (
    .clk(clk),
    .nreset(nreset),
    .master_active(master_active),
    .update2d(update2d),
    .datamode(datamode),
    .ctrlmode(ctrlmode),
    .stride_reg(stride_reg),
    .count_reg(count_reg),
    .inner_count_reload(inner_count_reload),
    .srcaddr_reg(srcaddr_reg),
    .dstaddr_reg(dstaddr_reg),
    .access_in(access_in),
    .wait_in(wait_in),
    .count(count),
    .srcaddr(srcaddr),
    .dstaddr(dstaddr),
    .wait_out(wait_out),
    .access_out(access_out),
    .packet_in(packet_in),
    .packet_out(packet_out)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_nreset;
  reg [1-1:0] s_master_active;
  reg [1-1:0] s_update2d;
  reg [2-1:0] s_datamode;
  reg [5-1:0] s_ctrlmode;
  reg [32-1:0] s_stride_reg;
  reg [32-1:0] s_count_reg;
  reg [16-1:0] s_inner_count_reload;
  reg [AW-1:0] s_srcaddr_reg;
  reg [AW-1:0] s_dstaddr_reg;
  reg [1-1:0] s_access_in;
  reg [64-1:0] s_packet_in_lo;
  reg [PW_HIGH-1:0] s_packet_in_hi;
  reg [1-1:0] s_wait_in;
  reg [32-1:0] e_count;
  reg [AW-1:0] e_srcaddr;
  reg [AW-1:0] e_dstaddr;
  reg [1-1:0] e_wait_out;
  reg [1-1:0] e_access_out;
  reg [64-1:0] e_packet_out_lo;
  reg [PW_HIGH-1:0] e_packet_out_hi;
  reg [2047:0] stim_file, exp_file;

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
    nreset = 1'b0;
    master_active = '0;
    update2d = '0;
    datamode = '0;
    ctrlmode = '0;
    stride_reg = '0;
    count_reg = '0;
    inner_count_reload = '0;
    srcaddr_reg = '0;
    dstaddr_reg = '0;
    access_in = '0;
    packet_in_lo = '0;
    packet_in_hi = '0;
    wait_in = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h %h %h %h %h\n", s_nreset, s_master_active, s_update2d, s_datamode, s_ctrlmode, s_stride_reg, s_count_reg, s_inner_count_reload, s_srcaddr_reg, s_dstaddr_reg, s_access_in, s_packet_in_lo, s_packet_in_hi, s_wait_in);
      if (scan != 14) break;
      nreset = s_nreset[0];
      master_active = s_master_active;
      update2d = s_update2d;
      datamode = s_datamode;
      ctrlmode = s_ctrlmode;
      stride_reg = s_stride_reg;
      count_reg = s_count_reg;
      inner_count_reload = s_inner_count_reload;
      srcaddr_reg = s_srcaddr_reg;
      dstaddr_reg = s_dstaddr_reg;
      access_in = s_access_in;
      wait_in = s_wait_in;
      packet_in = {s_packet_in_hi, s_packet_in_lo};

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h\n", e_count, e_srcaddr, e_dstaddr, e_wait_out, e_access_out, e_packet_out_lo, e_packet_out_hi);
      if (scan != 7) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (count !== e_count ||
          srcaddr !== e_srcaddr ||
          dstaddr !== e_dstaddr ||
          wait_out !== e_wait_out ||
          access_out !== e_access_out ||
          packet_out_lo !== e_packet_out_lo ||
          packet_out_hi !== e_packet_out_hi) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(count=%h srcaddr=%h dstaddr=%h wait_out=%h access_out=%h packet_out_lo=%h packet_out_hi=%h) sc(e_count=%h e_srcaddr=%h e_dstaddr=%h e_wait_out=%h e_access_out=%h e_packet_out_lo=%h e_packet_out_hi=%h)", cycle, count, srcaddr, dstaddr, wait_out, access_out, packet_out_lo, packet_out_hi, e_count, e_srcaddr, e_dstaddr, e_wait_out, e_access_out, e_packet_out_lo, e_packet_out_hi);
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
      $display("[rtl] EDMA_DP COSIM PASS");
    end else begin
      $display("[rtl] EDMA_DP COSIM FAIL");
      $fatal(1);
    end
    $finish;
  end

  initial begin
    #2000000;
    $display("[rtl] COSIM FAIL: timeout");
    $fatal(1);
  end
endmodule
