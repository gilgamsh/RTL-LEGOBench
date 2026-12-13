module tb;
  parameter AW=32; parameter PW=3*AW+8;
  logic vdd=1,vss=0,clk=0,nreset=0,irq,access_in=0,wait_out,access_out,wait_in=0,reg_access_in=0,reg_wait_out,reg_access_out,reg_wait_in=0;
  logic [PW-1:0] packet_in=0,packet_out,reg_packet_in=0,reg_packet_out;
  integer transfer_count,index;
  edma #(.AW(AW),.PW(PW)) dut(.*); always #5 clk=~clk;
  function automatic [PW-1:0] pkt(input logic wr,input logic [1:0] dm,input logic [4:0] cm,input logic [AW-1:0] dst,input logic [AW-1:0] data,input logic [AW-1:0] src);
    pkt=0; pkt[0]=wr; pkt[2:1]=dm; pkt[7:3]=cm; pkt[8 +: AW]=dst; pkt[8+AW +: AW]=data; pkt[8+2*AW +: AW]=src;
  endfunction
  task automatic write_reg(input [4:0] addr,input logic [AW-1:0] val);
    begin
      @(negedge clk);reg_packet_in=pkt(1,2'b00,0,addr,val,0);reg_access_in=1;
      @(negedge clk);reg_access_in=0;reg_packet_in=0;
    end
  endtask
  task automatic apply_reset;
    begin
      nreset=1;#1;nreset=0;access_in=0;wait_in=0;reg_access_in=0;reg_wait_in=0;
      #2;if(irq!==0 || access_out!==0 || reg_access_out!==0) $fatal(1,"AW=%0d async reset failed",AW);
      @(negedge clk);nreset=1;
    end
  endtask
  task automatic expect_transfer(input logic [AW-1:0] expected_dst,input logic [1:0] expected_mode);
    integer timeout;
    begin
      timeout=0;
      @(posedge clk);#1;
      while(!access_out && timeout<12) begin
        @(posedge clk);#1;timeout=timeout+1;
      end
      if(!access_out) $fatal(1,"AW=%0d transfer timeout",AW);
      if(packet_out[8+:AW]!==expected_dst || packet_out[2:1]!==expected_mode || packet_out[0]!==0)
        $fatal(1,"AW=%0d transfer mismatch dst=%h mode=%b",AW,packet_out[8+:AW],packet_out[2:1]);
      transfer_count=transfer_count+1;
    end
  endtask
  initial begin
    transfer_count=0;apply_reset();

    // Exact slave packet pass-through and downstream backpressure hold.
    @(negedge clk);packet_in=pkt(1,2'b10,5'h12,AW'(42),AW'(99),AW'(7));access_in=1;
    @(posedge clk);#1;if(access_out!==1 || packet_out!==packet_in) $fatal(1,"AW=%0d slave passthrough failed",AW);
    @(negedge clk);wait_in=1;packet_in=pkt(0,1,3,AW'(11),AW'(22),AW'(33));
    @(posedge clk);#1;if(wait_out!==1 || packet_out===packet_in) $fatal(1,"AW=%0d backpressure hold failed",AW);
    @(negedge clk);wait_in=0;
    @(posedge clk);#1;if(packet_out!==packet_in) $fatal(1,"AW=%0d backpressure release failed",AW);
    @(negedge clk);access_in=0;

    // Secure masked-region match is safe; either source or destination outside raises IRQ.
    apply_reset();write_reg(8,AW'(32'h00001000));write_reg(9,AW'(32'hfffff000));
    write_reg(3,AW'(32'h00001234));write_reg(4,AW'(32'h00001abc));repeat(3) @(posedge clk);#1;
    if(irq!==0) $fatal(1,"AW=%0d safe region flagged",AW);
    write_reg(3,AW'(32'h00002000));repeat(3) @(posedge clk);#1;
    if(irq!==1) $fatal(1,"AW=%0d security IRQ missing",AW);

    if(AW>32) begin
      apply_reset();write_reg(8,64'h00000055_00001000);write_reg(9,64'hffffffff_fffff000);
      write_reg(3,64'h00001234);write_reg(5,64'h00000055);
      write_reg(4,64'h00001abc);write_reg(6,64'h00000055);repeat(3) @(posedge clk);#1;
      if(irq!==0) $fatal(1,"AW=64 high address halves not stored");
      write_reg(5,64'h00000066);repeat(3) @(posedge clk);#1;
      if(irq!==1) $fatal(1,"AW=64 high address violation missing");
    end

    // Manual two-transfer DMA honors count, stride, packet mode, and backpressure.
    apply_reset();write_reg(9,'0);write_reg(2,AW'(2));
    write_reg(1,AW'(32'h00020001));write_reg(3,AW'(10));write_reg(4,AW'(20));
    write_reg(0,AW'(32'h0000004b));
    expect_transfer(AW'(22),2'b10);expect_transfer(AW'(24),2'b10);
    repeat(3) @(posedge clk);#1;if(access_out!==0) $fatal(1,"AW=%0d count did not stop DMA",AW);

    // 2D count {rows=2, inner=3} reloads the inner count without an address gap.
    apply_reset();write_reg(9,'0);write_reg(2,AW'(32'h00020003));
    write_reg(1,AW'(32'h00020001));write_reg(3,AW'(100));write_reg(4,AW'(200));
    write_reg(0,AW'(32'h0000000b));
    expect_transfer(AW'(202),0);expect_transfer(AW'(204),0);expect_transfer(AW'(206),0);
    expect_transfer(AW'(208),0);expect_transfer(AW'(210),0);expect_transfer(AW'(212),0);
    repeat(3) @(posedge clk);#1;if(access_out!==0) $fatal(1,"AW=%0d 2D count did not terminate",AW);

    // Fetch mode emits five unique descriptor requests and obeys register backpressure.
    apply_reset();write_reg(0,AW'((32'h0040<<16)|3));
    reg_wait_in=1;repeat(2) @(posedge clk);#1;
    if(reg_access_out!==1 || reg_packet_out[8+:AW]!==AW'(16'h0040)) $fatal(1,"AW=%0d fetch0 missing",AW);
    @(negedge clk);reg_wait_in=0;
    for(index=1;index<5;index=index+1) begin
      @(posedge clk);#1;
      if(reg_access_out!==1 || reg_packet_out[0]!==0 || reg_packet_out[2:1]!==3 ||
         reg_packet_out[8+:AW]!==AW'(16'h0040+8*index)) $fatal(1,"AW=%0d fetch packet %0d invalid",AW,index);
    end

    nreset=0;#1;if(irq!==0) $fatal(1,"AW=%0d reset did not clear IRQ",AW);
    $display("edma_0008 functional PASS"); $finish;
  end
endmodule
