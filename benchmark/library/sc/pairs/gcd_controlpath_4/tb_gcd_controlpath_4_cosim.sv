// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_gcd_controlpath_4_cosim;
  reg       clk;
  reg       rst;
  reg       go;
  reg       equal;
  reg       greater_than;
  wire [1:0] controlpath_state;
  wire       done;

  gcd_controlpath_4 dut (
    .clk(clk),
    .rst(rst),
    .go(go),
    .equal(equal),
    .greater_than(greater_than),
    .controlpath_state(controlpath_state),
    .done(done)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_go;
  reg [63:0]   stim_equal;
  reg [63:0]   stim_greater_than;
  reg [63:0]   exp_state;
  reg [63:0]   exp_done;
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
    go = 1'b0;
    equal = 1'b0;
    greater_than = 1'b0;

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
      scan = $fscanf(fd_stim, "%d %d %d %d\n", stim_rst, stim_go, stim_equal,
                     stim_greater_than);
      if (scan != 4) begin
        break;
      end
      rst = stim_rst[0];
      go = stim_go[0];
      equal = stim_equal[0];
      greater_than = stim_greater_than[0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d\n", exp_state, exp_done);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (controlpath_state !== exp_state[1:0] || done !== exp_done[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(state=%b done=%b) sc(state=%b done=%b)",
                 cycle, controlpath_state, done, exp_state[1:0], exp_done[0]);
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
      $display("[rtl] GCD_CONTROLPATH_4 COSIM PASS");
    end else begin
      $display("[rtl] GCD_CONTROLPATH_4 COSIM FAIL");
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
