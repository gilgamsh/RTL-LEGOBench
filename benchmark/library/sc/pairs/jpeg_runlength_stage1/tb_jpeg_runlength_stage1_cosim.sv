// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_jpeg_runlength_stage1_cosim;
  reg                clk_in;
  reg                reset_in;
  reg                enable_in;
  reg                go_in;
  reg  signed [11:0] din_in;
  wire [3:0]         rlen_out;
  wire [3:0]         size_out;
  wire signed [11:0] amp_out;
  wire               den_out;
  wire               dcterm_out;

  jpeg_runlength_stage1 dut (
    .clk_in(clk_in),
    .reset_in(reset_in),
    .enable_in(enable_in),
    .go_in(go_in),
    .din_in(din_in),
    .rlen_out(rlen_out),
    .size_out(size_out),
    .amp_out(amp_out),
    .den_out(den_out),
    .dcterm_out(dcterm_out)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_reset;
  reg [63:0]   stim_enable;
  reg [63:0]   stim_go;
  reg [63:0]   stim_din;
  reg [63:0]   exp_rlen;
  reg [63:0]   exp_size;
  reg [63:0]   exp_amp;
  reg [63:0]   exp_den;
  reg [63:0]   exp_dcterm;
  reg [1023:0] stim_file;
  reg [1023:0] exp_file;

  initial begin
    clk_in = 1'b0;
    forever #5 clk_in = ~clk_in;
  end

  initial begin
    if (!$value$plusargs("STIM=%s", stim_file) ||
        !$value$plusargs("EXP=%s", exp_file)) begin
      $display("COSIM ERROR: pass +STIM=<file> +EXP=<file>");
      $finish;
    end

    cycle = 0;
    mismatches = 0;
    reset_in = 1'b0;
    enable_in = 1'b0;
    go_in = 1'b0;
    din_in = '0;

    fd_stim = $fopen(stim_file, "r");
    fd_exp = $fopen(exp_file, "r");
    if (fd_stim == 0 || fd_exp == 0) begin
      $display("COSIM ERROR: cannot open %0s or %0s", stim_file, exp_file);
      $finish;
    end
    scan = $fgets(hdr, fd_stim);
    scan = $fgets(hdr, fd_exp);

    while (!$feof(fd_stim)) begin
      @(negedge clk_in);
      scan = $fscanf(fd_stim, "%d %d %d %h\n", stim_reset, stim_enable, stim_go,
                     stim_din);
      if (scan != 4) begin
        break;
      end
      reset_in = stim_reset[0];
      enable_in = stim_enable[0];
      go_in = stim_go[0];
      din_in = stim_din[11:0];

      @(posedge clk_in);
      #1;

      scan = $fscanf(fd_exp, "%h %h %h %d %d\n", exp_rlen, exp_size, exp_amp,
                     exp_den, exp_dcterm);
      if (scan != 5) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (rlen_out !== exp_rlen[3:0] || size_out !== exp_size[3:0] ||
          amp_out !== exp_amp[11:0] || den_out !== exp_den[0] ||
          dcterm_out !== exp_dcterm[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(rlen=%h size=%h amp=%h den=%b dcterm=%b) sc(rlen=%h size=%h amp=%h den=%b dcterm=%b)",
                 cycle, rlen_out, size_out, amp_out, den_out, dcterm_out,
                 exp_rlen[3:0], exp_size[3:0], exp_amp[11:0], exp_den[0],
                 exp_dcterm[0]);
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
      $display("[rtl] JPEG_RUNLENGTH_STAGE1 COSIM PASS");
    end else begin
      $display("[rtl] JPEG_RUNLENGTH_STAGE1 COSIM FAIL");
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
