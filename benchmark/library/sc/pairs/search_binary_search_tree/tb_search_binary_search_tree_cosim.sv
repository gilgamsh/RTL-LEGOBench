// SPDX-License-Identifier: MIT
//
// Co-simulation harness: drives the frozen RTL with the stimulus produced by
// the M_P companion and checks that the RTL output stream matches the
// companion's output stream cycle by cycle.
//
//   vvp tb_rtl +STIM=<stim.txt> +EXP=<sc_out.txt>
`timescale 1ns/1ps

module tb_search_binary_search_tree_cosim;
  localparam integer DATA_WIDTH = 12;
  localparam integer ARRAY_SIZE = 5;
  localparam integer PTR_WIDTH  = 4;

  reg                              clk;
  reg                              reset;
  reg                              start;
  reg  [DATA_WIDTH-1:0]            search_key;
  reg  [PTR_WIDTH-1:0]             root;
  reg  [ARRAY_SIZE*DATA_WIDTH-1:0] keys;
  reg  [ARRAY_SIZE*PTR_WIDTH-1:0]  left_child;
  reg  [ARRAY_SIZE*PTR_WIDTH-1:0]  right_child;
  wire [PTR_WIDTH-1:0]             key_position;
  wire                             complete_found;
  wire                             search_invalid;

  search_binary_search_tree #(
    .DATA_WIDTH(DATA_WIDTH),
    .ARRAY_SIZE(ARRAY_SIZE)
  ) dut (
    .clk(clk),
    .reset(reset),
    .start(start),
    .search_key(search_key),
    .root(root),
    .keys(keys),
    .left_child(left_child),
    .right_child(right_child),
    .key_position(key_position),
    .complete_found(complete_found),
    .search_invalid(search_invalid)
  );

  integer      fd_stim;
  integer      fd_exp;
  integer      scan;
  integer      cycle;
  integer      mismatches;
  reg [1023:0] hdr;
  reg [63:0]   stim_reset;
  reg [63:0]   stim_start;
  reg [63:0]   stim_key;
  reg [63:0]   stim_root;
  reg [127:0]  stim_keys;
  reg [63:0]   stim_left;
  reg [63:0]   stim_right;
  reg [63:0]   exp_pos;
  reg [63:0]   exp_found;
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
    reset = 1'b0;
    start = 1'b0;
    search_key = '0;
    root = '0;
    keys = '0;
    left_child = '0;
    right_child = '0;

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
      scan = $fscanf(fd_stim, "%d %d %h %h %h %h %h\n", stim_reset, stim_start,
                     stim_key, stim_root, stim_keys, stim_left, stim_right);
      if (scan != 7) begin
        break;
      end
      reset = stim_reset[0];
      start = stim_start[0];
      search_key = stim_key[DATA_WIDTH-1:0];
      root = stim_root[PTR_WIDTH-1:0];
      keys = stim_keys[ARRAY_SIZE*DATA_WIDTH-1:0];
      left_child = stim_left[ARRAY_SIZE*PTR_WIDTH-1:0];
      right_child = stim_right[ARRAY_SIZE*PTR_WIDTH-1:0];

      @(posedge clk);
      #1;

      scan = $fscanf(fd_exp, "%h %d %d\n", exp_pos, exp_found, exp_invalid);
      if (scan != 3) begin
        $display("COSIM ERROR: expectation file ended at cycle %0d", cycle);
        mismatches = mismatches + 1;
        break;
      end
      if (key_position !== exp_pos[PTR_WIDTH-1:0] ||
          complete_found !== exp_found[0] || search_invalid !== exp_invalid[0]) begin
        mismatches = mismatches + 1;
        $display("COSIM MISMATCH cycle %0d: rtl(pos=%h found=%b invalid=%b) sc(pos=%h found=%b invalid=%b)",
                 cycle, key_position, complete_found, search_invalid,
                 exp_pos[PTR_WIDTH-1:0], exp_found[0], exp_invalid[0]);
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
      $display("[rtl] SEARCH_BINARY_SEARCH_TREE COSIM PASS");
    end else begin
      $display("[rtl] SEARCH_BINARY_SEARCH_TREE COSIM FAIL");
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
