// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// N and WIDTH must stay in sync with Params in selection_sort_params.h.
`timescale 1ns/1ps

module tb_selection_sort_cosim;
  localparam integer N     = 8;
  localparam integer WIDTH = 8;

  reg                  clk;
  reg                  rst;
  reg                  start;
  reg  [N*WIDTH-1:0]   in_data;
  wire                 done;
  wire [N*WIDTH-1:0]   out_data;

  selection_sorting_engine #(.N(N), .WIDTH(WIDTH)) dut (
    .clk(clk),
    .rst(rst),
    .start(start),
    .in_data(in_data),
    .done(done),
    .out_data(out_data)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_start;
  reg [127:0]  stim_in;
  reg [63:0]   exp_done;
  reg [127:0]  exp_out;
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
    rst = 1'b0;
    start = 1'b0;
    in_data = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h\n", stim_rst, stim_start, stim_in);
      if (scan != 3) begin
        break;
      end
      rst = stim_rst[0];
      start = stim_start[0];
      in_data = stim_in[N*WIDTH-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %h\n", exp_done, exp_out);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (done !== exp_done[0] || out_data !== exp_out[N*WIDTH-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(done=%b out=%h) sc(done=%b out=%h)",
                 cycle, done, out_data, exp_done[0], exp_out[N*WIDTH-1:0]);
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
      $display("[rtl] SELECTION_SORT COSIM PASS");
    end else begin
      $display("[rtl] SELECTION_SORT COSIM FAIL");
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
