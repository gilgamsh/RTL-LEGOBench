module tb;
  localparam int NBW_DATA = 64;
  localparam int NBW_KEY = 192;
  logic clk = 0;
  logic rst_async_n = 1;
  logic i_valid = 0;
  logic [1:NBW_DATA] i_data = '0;
  logic [1:NBW_KEY] i_key = '0;
  logic o_valid;
  logic [1:NBW_DATA] o_data;
  integer failures = 0;

  des3_enc dut (.*);
  always #5 clk = ~clk;

  initial begin
    #1 rst_async_n = 0;
    #1;
    if (o_valid !== 1'b0) begin
      $display("reset did not clear o_valid");
      failures++;
    end
    rst_async_n = 1;
    repeat (2) @(posedge clk);

    @(negedge clk);
    i_data = 64'h0123456789abcdef;
    i_key = 192'h0123456789abcdeffedcba9876543210abcdef9876543210;
    i_valid = 1;
    @(posedge clk);
    @(negedge clk);
    i_valid = 0;
    repeat (47) @(posedge clk);
    #1;
    if (!o_valid || o_data !== 64'ha4688b153da3f95b) begin
      $display("latency or EDE result failed valid=%b data=%h", o_valid, o_data);
      failures++;
    end
    @(posedge clk);
    #1;
    if (o_valid) begin
      $display("o_valid did not clear after one-cycle pulse");
      failures++;
    end

    if (failures != 0) $fatal(1, "DES_0005 public smoke failed: %0d", failures);
    $display("DES_0005 public smoke PASS");
    $finish;
  end
endmodule
