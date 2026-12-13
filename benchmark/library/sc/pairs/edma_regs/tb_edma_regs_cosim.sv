// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_edma_regs_cosim;
  localparam integer AW = 32;
  localparam integer PW = 3*AW+8;
  localparam integer PW_HIGH = PW-64;

  reg clk;
  reg nreset;
  reg [1-1:0] reg_access_in;
  reg [64-1:0] reg_packet_in_lo;
  reg [PW_HIGH-1:0] reg_packet_in_hi;
  reg [1-1:0] fetch_access;
  reg [64-1:0] fetch_packet_lo;
  reg [PW_HIGH-1:0] fetch_packet_hi;
  reg [32-1:0] count;
  reg [AW-1:0] dstaddr;
  reg [AW-1:0] srcaddr;
  reg [4-1:0] dma_state;
  reg [1-1:0] update;
  reg [1-1:0] update2d;
  wire [1-1:0] reg_wait_out;
  wire [1-1:0] reg_access_out;
  wire [64-1:0] reg_packet_out_lo;
  wire [PW_HIGH-1:0] reg_packet_out_hi;
  wire [1-1:0] dma_en;
  wire [1-1:0] mastermode;
  wire [1-1:0] manualmode;
  wire [2-1:0] datamode;
  wire [5-1:0] ctrlmode;
  wire [1-1:0] chainmode;
  wire [1-1:0] irq;
  wire [16-1:0] next_descr;
  wire [16-1:0] curr_descr;
  wire [32-1:0] stride_reg;
  wire [32-1:0] count_reg;
  wire [16-1:0] inner_count_reload;
  wire [AW-1:0] dstaddr_reg;
  wire [AW-1:0] srcaddr_reg;
  wire [AW-1:0] secure_base_reg;
  wire [AW-1:0] secure_mask_reg;
  reg [PW-1:0] reg_packet_in;
  wire [PW-1:0] reg_packet_out;
  reg [PW-1:0] fetch_packet;
  assign reg_packet_out_lo = reg_packet_out[63:0];
  assign reg_packet_out_hi = reg_packet_out[PW-1:64];

  edma_regs_edma_0008 #(
    .AW(AW)
  ) dut (
    .clk(clk),
    .nreset(nreset),
    .reg_access_in(reg_access_in),
    .fetch_access(fetch_access),
    .count(count),
    .dstaddr(dstaddr),
    .srcaddr(srcaddr),
    .dma_state(dma_state),
    .update(update),
    .update2d(update2d),
    .reg_wait_out(reg_wait_out),
    .reg_access_out(reg_access_out),
    .dma_en(dma_en),
    .mastermode(mastermode),
    .manualmode(manualmode),
    .datamode(datamode),
    .ctrlmode(ctrlmode),
    .chainmode(chainmode),
    .irq(irq),
    .next_descr(next_descr),
    .curr_descr(curr_descr),
    .stride_reg(stride_reg),
    .count_reg(count_reg),
    .inner_count_reload(inner_count_reload),
    .dstaddr_reg(dstaddr_reg),
    .srcaddr_reg(srcaddr_reg),
    .secure_base_reg(secure_base_reg),
    .secure_mask_reg(secure_mask_reg),
    .reg_packet_in(reg_packet_in),
    .reg_packet_out(reg_packet_out),
    .fetch_packet(fetch_packet)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_nreset;
  reg [1-1:0] s_reg_access_in;
  reg [64-1:0] s_reg_packet_in_lo;
  reg [PW_HIGH-1:0] s_reg_packet_in_hi;
  reg [1-1:0] s_fetch_access;
  reg [64-1:0] s_fetch_packet_lo;
  reg [PW_HIGH-1:0] s_fetch_packet_hi;
  reg [32-1:0] s_count;
  reg [AW-1:0] s_dstaddr;
  reg [AW-1:0] s_srcaddr;
  reg [4-1:0] s_dma_state;
  reg [1-1:0] s_update;
  reg [1-1:0] s_update2d;
  reg [1-1:0] e_reg_wait_out;
  reg [1-1:0] e_reg_access_out;
  reg [64-1:0] e_reg_packet_out_lo;
  reg [PW_HIGH-1:0] e_reg_packet_out_hi;
  reg [1-1:0] e_dma_en;
  reg [1-1:0] e_mastermode;
  reg [1-1:0] e_manualmode;
  reg [2-1:0] e_datamode;
  reg [5-1:0] e_ctrlmode;
  reg [1-1:0] e_chainmode;
  reg [1-1:0] e_irq;
  reg [16-1:0] e_next_descr;
  reg [16-1:0] e_curr_descr;
  reg [32-1:0] e_stride_reg;
  reg [32-1:0] e_count_reg;
  reg [16-1:0] e_inner_count_reload;
  reg [AW-1:0] e_dstaddr_reg;
  reg [AW-1:0] e_srcaddr_reg;
  reg [AW-1:0] e_secure_base_reg;
  reg [AW-1:0] e_secure_mask_reg;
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
    reg_access_in = '0;
    reg_packet_in_lo = '0;
    reg_packet_in_hi = '0;
    fetch_access = '0;
    fetch_packet_lo = '0;
    fetch_packet_hi = '0;
    count = '0;
    dstaddr = '0;
    srcaddr = '0;
    dma_state = '0;
    update = '0;
    update2d = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h %h %h %h %h %h %h %h %h %h %h\n", s_nreset, s_reg_access_in, s_reg_packet_in_lo, s_reg_packet_in_hi, s_fetch_access, s_fetch_packet_lo, s_fetch_packet_hi, s_count, s_dstaddr, s_srcaddr, s_dma_state, s_update, s_update2d);
      if (scan != 13) break;
      nreset = s_nreset[0];
      reg_access_in = s_reg_access_in;
      fetch_access = s_fetch_access;
      count = s_count;
      dstaddr = s_dstaddr;
      srcaddr = s_srcaddr;
      dma_state = s_dma_state;
      update = s_update;
      update2d = s_update2d;
      reg_packet_in = {s_reg_packet_in_hi, s_reg_packet_in_lo};
      fetch_packet = {s_fetch_packet_hi, s_fetch_packet_lo};

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h\n", e_reg_wait_out, e_reg_access_out, e_reg_packet_out_lo, e_reg_packet_out_hi, e_dma_en, e_mastermode, e_manualmode, e_datamode, e_ctrlmode, e_chainmode, e_irq, e_next_descr, e_curr_descr, e_stride_reg, e_count_reg, e_inner_count_reload, e_dstaddr_reg, e_srcaddr_reg, e_secure_base_reg, e_secure_mask_reg);
      if (scan != 20) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (reg_wait_out !== e_reg_wait_out ||
          reg_access_out !== e_reg_access_out ||
          reg_packet_out_lo !== e_reg_packet_out_lo ||
          reg_packet_out_hi !== e_reg_packet_out_hi ||
          dma_en !== e_dma_en ||
          mastermode !== e_mastermode ||
          manualmode !== e_manualmode ||
          datamode !== e_datamode ||
          ctrlmode !== e_ctrlmode ||
          chainmode !== e_chainmode ||
          irq !== e_irq ||
          next_descr !== e_next_descr ||
          curr_descr !== e_curr_descr ||
          stride_reg !== e_stride_reg ||
          count_reg !== e_count_reg ||
          inner_count_reload !== e_inner_count_reload ||
          dstaddr_reg !== e_dstaddr_reg ||
          srcaddr_reg !== e_srcaddr_reg ||
          secure_base_reg !== e_secure_base_reg ||
          secure_mask_reg !== e_secure_mask_reg) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(reg_wait_out=%h reg_access_out=%h reg_packet_out_lo=%h reg_packet_out_hi=%h dma_en=%h mastermode=%h manualmode=%h datamode=%h ctrlmode=%h chainmode=%h irq=%h next_descr=%h curr_descr=%h stride_reg=%h count_reg=%h inner_count_reload=%h dstaddr_reg=%h srcaddr_reg=%h secure_base_reg=%h secure_mask_reg=%h) sc(e_reg_wait_out=%h e_reg_access_out=%h e_reg_packet_out_lo=%h e_reg_packet_out_hi=%h e_dma_en=%h e_mastermode=%h e_manualmode=%h e_datamode=%h e_ctrlmode=%h e_chainmode=%h e_irq=%h e_next_descr=%h e_curr_descr=%h e_stride_reg=%h e_count_reg=%h e_inner_count_reload=%h e_dstaddr_reg=%h e_srcaddr_reg=%h e_secure_base_reg=%h e_secure_mask_reg=%h)", cycle, reg_wait_out, reg_access_out, reg_packet_out_lo, reg_packet_out_hi, dma_en, mastermode, manualmode, datamode, ctrlmode, chainmode, irq, next_descr, curr_descr, stride_reg, count_reg, inner_count_reload, dstaddr_reg, srcaddr_reg, secure_base_reg, secure_mask_reg, e_reg_wait_out, e_reg_access_out, e_reg_packet_out_lo, e_reg_packet_out_hi, e_dma_en, e_mastermode, e_manualmode, e_datamode, e_ctrlmode, e_chainmode, e_irq, e_next_descr, e_curr_descr, e_stride_reg, e_count_reg, e_inner_count_reload, e_dstaddr_reg, e_srcaddr_reg, e_secure_base_reg, e_secure_mask_reg);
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
      $display("[rtl] EDMA_REGS COSIM PASS");
    end else begin
      $display("[rtl] EDMA_REGS COSIM FAIL");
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
