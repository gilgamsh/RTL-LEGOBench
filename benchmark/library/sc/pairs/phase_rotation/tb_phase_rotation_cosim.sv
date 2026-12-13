// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// Parameters must stay in sync with Params in phase_rotation_params.h; the pair
// manifest records the parameterization both sides were compiled with.
`timescale 1ns/1ps

module tb_phase_rotation_cosim;
  localparam integer NBW_IN_DATA  = 8;
  localparam integer NBW_COS      = 8;
  localparam integer NBW_MULT     = NBW_IN_DATA + NBW_COS;
  localparam integer NBW_SUM      = NBW_MULT + 1;
  localparam integer NBW_OUT_DATA = NBW_SUM;

  reg                                       clk;
  reg  signed [NBW_IN_DATA-1:0]             i_data_re;
  reg  signed [NBW_IN_DATA-1:0]             i_data_im;
  reg  signed [NBW_COS-1:0]                 i_cos;
  reg  signed [NBW_COS-1:0]                 i_sin;
  wire signed [NBW_OUT_DATA-1:0]            o_data_re;
  wire signed [NBW_OUT_DATA-1:0]            o_data_im;

  phase_rotation #(
    .NBW_IN_DATA (NBW_IN_DATA ),
    .NBW_COS     (NBW_COS     ),
    .NBW_MULT    (NBW_MULT    ),
    .NBW_SUM     (NBW_SUM     ),
    .NBW_OUT_DATA(NBW_OUT_DATA)
  ) dut (
    .clk(clk),
    .i_data_re(i_data_re),
    .i_data_im(i_data_im),
    .i_cos(i_cos),
    .i_sin(i_sin),
    .o_data_re(o_data_re),
    .o_data_im(o_data_im)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_re;
  reg [63:0]   stim_im;
  reg [63:0]   stim_cos;
  reg [63:0]   stim_sin;
  reg [63:0]   exp_re;
  reg [63:0]   exp_im;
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
    i_data_re = '0;
    i_data_im = '0;
    i_cos = '0;
    i_sin = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);  // skip "# cycles=..." header
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk);
      scan = $fscanf(fd_stim, "%h %h %h %h\n", stim_re, stim_im, stim_cos, stim_sin);
      if (scan != 4) begin
        break;
      end
      i_data_re = stim_re[NBW_IN_DATA-1:0];
      i_data_im = stim_im[NBW_IN_DATA-1:0];
      i_cos     = stim_cos[NBW_COS-1:0];
      i_sin     = stim_sin[NBW_COS-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", exp_re, exp_im);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (o_data_re !== exp_re[NBW_OUT_DATA-1:0] ||
          o_data_im !== exp_im[NBW_OUT_DATA-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(re=%h im=%h) sc(re=%h im=%h) in=(%h %h %h %h)",
                 cycle, o_data_re, o_data_im, exp_re[NBW_OUT_DATA-1:0],
                 exp_im[NBW_OUT_DATA-1:0], i_data_re, i_data_im, i_cos, i_sin);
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
      $display("[rtl] PHASE_ROTATION COSIM PASS");
    end else begin
      $display("[rtl] PHASE_ROTATION COSIM FAIL");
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
