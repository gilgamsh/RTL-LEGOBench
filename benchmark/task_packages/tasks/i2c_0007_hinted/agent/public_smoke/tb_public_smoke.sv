module tb;
  localparam int DW = 8;
  localparam int AW = 1;
  logic wclk = 0, rclk = 0;
  logic wrst = 1, rrst = 1, wen = 0, ren = 0;
  logic [DW-1:0] wdata = 0, rdata, held;
  logic full, empty;
  integer failures = 0;

  async_fifo #(.p_data_width(DW), .p_addr_width(AW)) dut (
    .i_wr_clk(wclk), .i_wr_rst_n(wrst), .i_wr_en(wen), .i_wr_data(wdata),
    .o_fifo_full(full), .i_rd_clk(rclk), .i_rd_rst_n(rrst), .i_rd_en(ren),
    .o_rd_data(rdata), .o_fifo_empty(empty)
  );
  always #5 wclk = ~wclk;
  always #7 rclk = ~rclk;

  task automatic put(input logic [DW-1:0] value);
    @(negedge wclk); wdata = value; wen = 1;
    @(negedge wclk); wen = 0;
  endtask

  task automatic get(input logic [DW-1:0] expected);
    @(negedge rclk); ren = 1;
    @(posedge rclk); #1;
    if (rdata !== expected) begin
      $display("read failed got=%h expected=%h", rdata, expected);
      failures++;
    end
    @(negedge rclk); ren = 0;
  endtask

  initial begin
    #1 wrst = 0; rrst = 0;
    #1;
    if (full !== 1'b0 || empty !== 1'b1) begin
      $display("reset flags failed full=%b empty=%b", full, empty);
      failures++;
    end
    wrst = 1; rrst = 1;

    put(8'h11);
    repeat (2) begin
      @(posedge rclk); #1;
      if (!empty) begin $display("write became visible too early"); failures++; end
    end
    @(posedge rclk); #1;
    if (empty) begin $display("write did not cross clock domain"); failures++; end
    get(8'h11);

    put(8'h22);
    put(8'h33);
    repeat (4) @(posedge wclk);
    if (!full) begin $display("full flag failed"); failures++; end
    get(8'h22);
    get(8'h33);
    repeat (3) @(posedge rclk);
    if (!empty) begin $display("empty flag failed"); failures++; end

    held = rdata;
    @(negedge rclk); ren = 1;
    @(posedge rclk); #1;
    if (!empty || rdata !== held) begin
      $display("empty read changed registered output");
      failures++;
    end
    @(negedge rclk); ren = 0;

    if (failures != 0) $fatal(1, "i2c_0007 public smoke failed: %0d", failures);
    $display("i2c_0007 public smoke PASS");
    $finish;
  end
endmodule
