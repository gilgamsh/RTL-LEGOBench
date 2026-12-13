// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// WIDTH must stay in sync with Params::kWidth in gcd_datapath_5_params.h.
`timescale 1ns/1ps

module tb_gcd_datapath_5_cosim;
  localparam integer WIDTH = 8;

  reg              clk;
  reg              rst;
  reg  [1:0]       controlpath_state;
  reg  [WIDTH-1:0] a;
  reg  [WIDTH-1:0] b;
  wire             equal;
  wire             greater_than;
  wire [WIDTH-1:0] out;

  gcd_datapath_5 #(.WIDTH(WIDTH)) dut (
    .clk(clk),
    .rst(rst),
    .A(a),
    .B(b),
    .controlpath_state(controlpath_state),
    .equal(equal),
    .greater_than(greater_than),
    .OUT(out)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_state;
  reg [63:0]   stim_a;
  reg [63:0]   stim_b;
  reg [63:0]   exp_equal;
  reg [63:0]   exp_gt;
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
    rst = 1'b0;
    controlpath_state = '0;
    a = '0;
    b = '0;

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
      scan = $fscanf(fd_stim, "%d %h %h %h\n", stim_rst, stim_state, stim_a, stim_b);
      if (scan != 4) begin
        break;
      end
      rst = stim_rst[0];
      controlpath_state = stim_state[1:0];
      a = stim_a[WIDTH-1:0];
      b = stim_b[WIDTH-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%d %d %h\n", exp_equal, exp_gt, exp_out);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (equal !== exp_equal[0] || greater_than !== exp_gt[0] ||
          out !== exp_out[WIDTH-1:0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(eq=%b gt=%b out=%h) sc(eq=%b gt=%b out=%h)",
                 cycle, equal, greater_than, out, exp_equal[0], exp_gt[0],
                 exp_out[WIDTH-1:0]);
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
      $display("[rtl] GCD_DATAPATH_5 COSIM PASS");
    end else begin
      $display("[rtl] GCD_DATAPATH_5 COSIM FAIL");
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
