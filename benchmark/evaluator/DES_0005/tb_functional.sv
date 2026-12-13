module tb;
  parameter NBW_DATA = 64;
  parameter NBW_KEY = 192;
  logic clk = 0, rst_async_n = 1, i_valid = 0;
  logic [1:NBW_DATA] i_data = '0;
  logic [1:NBW_KEY] i_key = '0;
  logic o_valid;
  logic [1:64] o_data;
  integer cycle = 0, failures = 0, seen = 0;
  des3_enc dut (.*);
  always #5 clk = ~clk;

  task automatic drive(input [63:0] data, input [191:0] key);
    @(negedge clk); i_data <= data; i_key <= key; i_valid <= 1;
  endtask

  initial begin
    if (dut.NBW_DATA != 64 || dut.NBW_KEY != 192)
      $fatal(1, "unsupported/default parameter mismatch");
    #1 rst_async_n <= 0;
    #1;
    if (o_valid !== 1'b0) $fatal(1, "o_valid not asynchronously cleared");
    rst_async_n <= 1;
    repeat (2) @(posedge clk);
    drive(64'h0123456789abcdef, 192'h0123456789abcdeffedcba9876543210abcdef9876543210);
    drive(64'hfedcba9876543210, 192'h0123456789abcdeffedcba9876543210abcdef9876543210);
    drive(64'h4321432143214321, 192'hb1fecafebebab1feabcdabcdabcdabcd8765432187654321);
    drive(64'h123456789abcdef0, 192'hb1fecafebebab1feabcdabcdabcdabcd8765432187654321);
    drive(64'h1234123412341234, 192'habcdabcdabcdabcd8765432187654321b1fecafebebab1fe);
    @(negedge clk); i_valid <= 0;
    repeat (90) begin
      @(posedge clk); cycle = cycle + 1;
      if (o_valid) begin
        seen = seen + 1;
        $display("OUT %0d %h", seen, o_data);
        case (seen)
          1: if (o_data !== 64'ha4688b153da3f95b) failures = failures + 1;
          2: if (o_data !== 64'h7b9325d305515107) failures = failures + 1;
          3: if (o_data !== 64'h2749c9efcaed543a) failures = failures + 1;
          4: if (o_data !== 64'h984d23ecef8df5fd) failures = failures + 1;
          5: if (o_data !== 64'h972161012599c927) failures = failures + 1;
          default: failures = failures + 1;
        endcase
      end
    end
    if (seen != 5 || failures != 0) $fatal(1, "DES_0005 functional failure seen=%0d failures=%0d", seen, failures);
    $display("DES_0005 functional PASS");
    $finish;
  end
endmodule
