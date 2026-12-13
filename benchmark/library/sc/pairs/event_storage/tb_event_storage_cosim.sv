// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// Parameters must stay in sync with Params in event_storage_params.h.
`timescale 1ns/1ps

module tb_event_storage_cosim;
  localparam integer NBW_STR = 4;
  localparam integer NS_EVT  = 4;
  localparam integer NBW_EVT = 2;

  reg                      clk;
  reg                      rst_async_n;
  reg                      i_en_overflow;
  reg  [NS_EVT-1:0]        i_event;
  reg  [NBW_STR-1:0]       i_data;
  reg                      i_bypass;
  reg  [NBW_EVT-1:0]       i_raddr;
  wire [NBW_STR-1:0]       o_data;

  event_storage #(
    .NBW_STR(NBW_STR),
    .NS_EVT(NS_EVT),
    .NBW_EVT(NBW_EVT)
  ) dut (
    .clk(clk),
    .rst_async_n(rst_async_n),
    .i_en_overflow(i_en_overflow),
    .i_event(i_event),
    .i_data(i_data),
    .i_bypass(i_bypass),
    .i_raddr(i_raddr),
    .o_data(o_data)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst_n;
  reg [63:0]   stim_ovf;
  reg [63:0]   stim_event;
  reg [63:0]   stim_data;
  reg [63:0]   stim_bypass;
  reg [63:0]   stim_raddr;
  reg [63:0]   exp_out;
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
    rst_async_n = 1'b0;
    i_en_overflow = 1'b0;
    i_event = '0;
    i_data = '0;
    i_bypass = 1'b0;
    i_raddr = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h %h %d %h\n", stim_rst_n, stim_ovf,
                     stim_event, stim_data, stim_bypass, stim_raddr);
      if (scan != 6) begin
        break;
      end
      rst_async_n = stim_rst_n[0];
      i_en_overflow = stim_ovf[0];
      i_event = stim_event[NS_EVT-1:0];
      i_data = stim_data[NBW_STR-1:0];
      i_bypass = stim_bypass[0];
      i_raddr = stim_raddr[NBW_EVT-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h\n", exp_out);
      if (scan != 1) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data !== exp_out[NBW_STR-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(o_data=%h) sc(o_data=%h)", cycle,
                 o_data, exp_out[NBW_STR-1:0]);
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
      $display("[rtl] EVENT_STORAGE COSIM PASS");
    end else begin
      $display("[rtl] EVENT_STORAGE COSIM FAIL");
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
