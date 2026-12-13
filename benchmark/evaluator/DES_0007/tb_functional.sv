module tb;
  parameter NBW_DATA = 64;
  parameter NBW_KEY = 192;
  logic clk = 0, rst_async_n = 1, i_start = 0;
  logic [1:NBW_DATA] i_data = '0;
  logic [1:NBW_KEY] i_key = '0;
  logic o_done;
  logic [1:NBW_DATA] o_data;

  des3_dec dut (.*);
  always #5 clk = ~clk;

  task automatic request_and_check(
    input logic [63:0] data,
    input logic [191:0] key,
    input logic [63:0] expected,
    input logic inject_busy
  );
    begin
      @(negedge clk); i_data = data; i_key = key; i_start = 1;
      @(posedge clk); #1;
      if (o_done !== 1'b0) $fatal(1, "o_done did not clear on accepted start");
      @(negedge clk); i_start = 0;
      if (inject_busy) begin
        i_data = ~data; i_key = ~key; i_start = 1;
      end
      repeat (46) begin
        @(posedge clk); #1;
        if (o_done !== 1'b0) $fatal(1, "completion occurred before 48 cycles");
      end
      @(posedge clk); #1;
      if (o_done !== 1'b1) $fatal(1, "completion did not occur at 48 cycles");
      if (o_data !== expected) $fatal(1, "expected %h got %h", expected, o_data);
      @(negedge clk); i_start = 0; i_data = '0; i_key = '0;
      repeat (3) begin
        @(posedge clk); #1;
        if (o_done !== 1'b1 || o_data !== expected)
          $fatal(1, "completed result not stable while idle");
      end
    end
  endtask

  initial begin
    if (dut.NBW_DATA != 64 || dut.NBW_KEY != 192)
      $fatal(1, "unsupported/default parameter mismatch");
    #1 rst_async_n = 0;
    #1;
    if (o_done !== 1'b1 || o_data !== '0)
      $fatal(1, "asynchronous reset did not immediately set idle state");
    rst_async_n = 1;
    repeat (2) @(posedge clk);

    request_and_check(
      64'h0123456789abcdef,
      192'h0123456789abcdeffedcba9876543210abcdef9876543210,
      64'h29d92f40554ab5dc,
      1'b0
    );
    request_and_check(
      64'hfedcba9876543210,
      192'h0123456789abcdeffedcba9876543210abcdef9876543210,
      64'hf27a8ffec7e6be1e,
      1'b0
    );
    request_and_check(
      64'hfedcba9876543210,
      192'hbebacafe12345678b1fecafe876543219898898974744747,
      64'h64ff5c5ace7f03ba,
      1'b0
    );
    request_and_check(
      64'hb1fecafebebab1fe,
      192'hbebacafe12345678b1fecafe876543219898898974744747,
      64'hc78f7a5f19428db8,
      1'b0
    );
    request_and_check(
      64'h9ce3a83cc0a56c0c,
      192'hdddce022fb9231ba080953447959c46e910e92f3c29610bd,
      64'hfebf3c42c73ae3bb,
      1'b0
    );
    request_and_check(
      64'he6da55c7c6185250,
      192'h33f6f84b6d4e676e03d2ba9a7652afb05f17366a5ad13ee6,
      64'h76b2e628c81d4001,
      1'b0
    );
    request_and_check(
      64'h4321432143214321,
      192'hb1fecafebebab1feabcdabcdabcdabcd8765432187654321,
      64'h32966b20b88edf53,
      1'b1
    );

    @(negedge clk); i_start = 1; i_data = '1; i_key = '1;
    @(posedge clk); #1;
    @(negedge clk); i_start = 0;
    repeat (5) @(posedge clk);
    #2 rst_async_n = 0;
    #1;
    if (o_done !== 1'b1 || o_data !== '0)
      $fatal(1, "asynchronous reset did not abort work immediately");
    #1 rst_async_n = 1;
    repeat (50) begin
      @(posedge clk); #1;
      if (o_done !== 1'b1 || o_data !== '0)
        $fatal(1, "aborted request later completed");
    end
    $display("DES_0007 functional PASS");
    $finish;
  end
endmodule
