// SPDX-License-Identifier: MIT

// Co-simulation harness: drives the frozen RTL with the stimulus produced by the
// M_P companion and compares the RTL output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_dynamic_equalizer_cosim;
  localparam integer TAP_NUM = 7;
  localparam integer DATA_WIDTH = 16;
  localparam integer COEFF_WIDTH = 16;
  localparam integer MU = 15;
  localparam integer ACC_WIDTH = DATA_WIDTH+COEFF_WIDTH+1;
  localparam integer AUX_WIDTH = DATA_WIDTH+COEFF_WIDTH+1;
  localparam integer ERROR_WIDTH = DATA_WIDTH+(2*DATA_WIDTH+1);
  localparam integer CENTER_TAP = (TAP_NUM-1)/2;

  reg clk;
  reg rst_n;
  reg [DATA_WIDTH-1:0] data_in_real;
  reg [DATA_WIDTH-1:0] data_in_imag;
  wire [DATA_WIDTH-1:0] data_out_real;
  wire [DATA_WIDTH-1:0] data_out_imag;

  dynamic_equalizer #(
    .TAP_NUM(TAP_NUM),
    .DATA_WIDTH(DATA_WIDTH),
    .COEFF_WIDTH(COEFF_WIDTH),
    .MU(MU)
  ) dut (
    .clk(clk),
    .rst_n(rst_n),
    .data_in_real(data_in_real),
    .data_in_imag(data_in_imag),
    .data_out_real(data_out_real),
    .data_out_imag(data_out_imag)
  );

  integer fd_stim, fd_exp, scan, cycle, mismatches;
  reg [2047:0] hdr;
  reg [1-1:0] s_rst_n;
  reg [DATA_WIDTH-1:0] s_data_in_real;
  reg [DATA_WIDTH-1:0] s_data_in_imag;
  reg [DATA_WIDTH-1:0] e_data_out_real;
  reg [DATA_WIDTH-1:0] e_data_out_imag;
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
    rst_n = 1'b0;
    data_in_real = '0;
    data_in_imag = '0;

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
      scan = $fscanf(fd_stim, "%h %h %h\n", s_rst_n, s_data_in_real, s_data_in_imag);
      if (scan != 3) break;
      rst_n = s_rst_n[0];
      data_in_real = s_data_in_real;
      data_in_imag = s_data_in_imag;

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %h\n", e_data_out_real, e_data_out_imag);
      if (scan != 2) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (data_out_real !== e_data_out_real ||
          data_out_imag !== e_data_out_imag) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(data_out_real=%h data_out_imag=%h) sc(e_data_out_real=%h e_data_out_imag=%h)", cycle, data_out_real, data_out_imag, e_data_out_real, e_data_out_imag);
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
      $display("[rtl] DYNAMIC_EQUALIZER COSIM PASS");
    end else begin
      $display("[rtl] DYNAMIC_EQUALIZER COSIM FAIL");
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
