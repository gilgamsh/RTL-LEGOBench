module tb;
  parameter DW=8, AW=2; localparam DEPTH=1<<AW;
  logic wclk=0,rclk=0,wrst_n=1,rrst_n=1,wen=0,ren=0;
  logic[DW-1:0] wdata=0,rdata,held; logic full,empty; integer failures=0,i;
  async_fifo #(.p_data_width(DW),.p_addr_width(AW)) dut(
    .i_wr_clk(wclk),.i_wr_rst_n(wrst_n),.i_wr_en(wen),.i_wr_data(wdata),.o_fifo_full(full),
    .i_rd_clk(rclk),.i_rd_rst_n(rrst_n),.i_rd_en(ren),.o_rd_data(rdata),.o_fifo_empty(empty));
  always #5 wclk=~wclk; always #7 rclk=~rclk;
  task automatic put(input[DW-1:0] v); begin @(negedge wclk);wdata=v;wen=1;@(negedge wclk);wen=0;end endtask
  task automatic get(input[DW-1:0] exp); begin
    @(negedge rclk);ren=1;@(posedge rclk);#1;
    if(rdata!==exp)begin $display("READ FAIL got=%h expected=%h",rdata,exp);failures++;end
    @(negedge rclk);ren=0;end endtask
  initial begin
    #1 wrst_n=0;rrst_n=0;#1;if(full!==0||empty!==1)begin $display("reset flags wrong");failures++;end
    #6 wrst_n=1; #5 rrst_n=1;
    put(8'h40);
    // A two-flop write-pointer synchronizer plus registered empty logic keeps
    // empty asserted for two read clocks, then exposes the word on the third.
    @(posedge rclk);#1;if(!empty)begin $display("CDC latency failed cycle 1");failures++;end
    @(posedge rclk);#1;if(!empty)begin $display("CDC latency failed cycle 2");failures++;end
    @(posedge rclk);#1;if(empty)begin $display("CDC latency failed cycle 3");failures++;end
    for(i=1;i<DEPTH;i++)put(8'h40+i);
    repeat(4)@(posedge wclk); if(!full)begin $display("full failed at depth %0d",DEPTH);failures++;end
    put(8'hee); repeat(4)@(posedge rclk);
    for(i=0;i<DEPTH;i++)get(8'h40+i);
    repeat(4)@(posedge rclk);if(!empty)begin $display("empty failed");failures++;end
    held=rdata; @(negedge rclk);ren=1;@(posedge rclk);#1;
    if(rdata!==held)begin $display("empty read changed registered output");failures++;end
    @(negedge rclk);ren=0;
    // Independent domain resets restore their local flags immediately.
    put(8'ha5); #2 wrst_n=0; #1;if(full!==0)failures++;wrst_n=1;
    #2 rrst_n=0;#1;if(empty!==1)failures++;rrst_n=1;
    if(failures)$fatal(1,"%0d FIFO failures",failures);
    $display("async_fifo functional PASS AW=%0d",AW);$finish;
  end
endmodule
