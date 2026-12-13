// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
//
// Parameters must stay in sync with Params in swizzler_cycle.h; the pair
// manifest records the parameterization both sides were compiled with.
`timescale 1ns/1ps

module tb_swizzler_cosim;
  localparam integer NUM_LANES           = 4;
  localparam integer DATA_WIDTH          = 8;
  localparam integer REGISTER_OUTPUT     = 1;
  localparam integer ENABLE_PARITY_CHECK = 1;
  localparam integer OP_MODE_WIDTH       = 2;
  localparam integer SWIZZLE_MAP_WIDTH   = 3;

  reg                                      clk;
  reg                                      rst_n;
  reg                                      bypass;
  reg  [NUM_LANES*DATA_WIDTH-1:0]          data_in;
  reg  [NUM_LANES*SWIZZLE_MAP_WIDTH-1:0]   map_flat;
  reg  [OP_MODE_WIDTH-1:0]                 op_mode;
  wire [NUM_LANES*DATA_WIDTH-1:0]          data_out;
  wire                                     parity_error;
  wire                                     invalid_mapping_error;

  swizzler #(
    .NUM_LANES(NUM_LANES),
    .DATA_WIDTH(DATA_WIDTH),
    .REGISTER_OUTPUT(REGISTER_OUTPUT),
    .ENABLE_PARITY_CHECK(ENABLE_PARITY_CHECK),
    .OP_MODE_WIDTH(OP_MODE_WIDTH),
    .SWIZZLE_MAP_WIDTH(SWIZZLE_MAP_WIDTH)
  ) dut (
    .clk(clk),
    .rst_n(rst_n),
    .bypass(bypass),
    .data_in(data_in),
    .swizzle_map_flat(map_flat),
    .operation_mode(op_mode),
    .data_out(data_out),
    .parity_error(parity_error),
    .invalid_mapping_error(invalid_mapping_error)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_rst;
  reg [63:0]   stim_bypass;
  reg [63:0]   stim_map;
  reg [63:0]   stim_data;
  reg [63:0]   stim_op;
  reg [63:0]   exp_out;
  reg [63:0]   exp_parity;
  reg [63:0]   exp_invalid;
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
    rst_n = 1'b0;
    bypass = 1'b0;
    data_in = '0;
    map_flat = '0;
    op_mode = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h %h %h\n", stim_rst, stim_bypass,
                     stim_map, stim_data, stim_op);
      if (scan != 5) begin
        break;
      end
      rst_n = stim_rst[0];
      bypass = stim_bypass[0];
      map_flat = stim_map[NUM_LANES*SWIZZLE_MAP_WIDTH-1:0];
      data_in = stim_data[NUM_LANES*DATA_WIDTH-1:0];
      op_mode = stim_op[OP_MODE_WIDTH-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d\n", exp_out, exp_parity, exp_invalid);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (data_out !== exp_out[NUM_LANES*DATA_WIDTH-1:0] ||
          parity_error !== exp_parity[0] ||
          invalid_mapping_error !== exp_invalid[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(out=%h par=%b inv=%b) sc(out=%h par=%b inv=%b)",
                 cycle, data_out, parity_error, invalid_mapping_error,
                 exp_out[NUM_LANES*DATA_WIDTH-1:0], exp_parity[0], exp_invalid[0]);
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
      $display("[rtl] SWIZZLER COSIM PASS");
    end else begin
      $display("[rtl] SWIZZLER COSIM FAIL");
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
