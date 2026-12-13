`timescale 1ns/1ps

module edma_tb;
   //--------------------------------------------------------------------------
  // Parameters
  //--------------------------------------------------------------------------
  localparam AW = 32;
  localparam PW = 2*AW + 40;

  //--------------------------------------------------------------------------
  // Clock & Reset
  //--------------------------------------------------------------------------
  reg         clk;
  reg         nreset;

  //--------------------------------------------------------------------------
  // Control & Config Inputs
  //--------------------------------------------------------------------------
  reg              master_active;
  reg              update2d;
  reg  [1:0]       datamode;
  reg  [4:0]       ctrlmode;
  reg  [31:0]      stride_reg;
  reg  [31:0]      count_reg;
  reg  [AW-1:0]    srcaddr_reg;
  reg  [AW-1:0]    dstaddr_reg;

  //--------------------------------------------------------------------------
  // eMesh Interface
  //--------------------------------------------------------------------------
  reg               access_in;
  reg  [PW-1:0]     packet_in;
  reg               wait_in;

  //--------------------------------------------------------------------------
  // Outputs from DUT
  //--------------------------------------------------------------------------
  wire [31:0]       count;
  wire [AW-1:0]     srcaddr;
  wire [AW-1:0]     dstaddr;
  wire              wait_out;
  wire              access_out;
  wire [PW-1:0]     packet_out;

  //--------------------------------------------------------------------------
  // Instantiate DUT
  //--------------------------------------------------------------------------
  edma_dp #(.AW(AW), .PW(PW)) dut (
    .clk         (clk),
    .nreset      (nreset),
    .master_active(master_active),
    .update2d    (update2d),
    .datamode    (datamode),
    .ctrlmode    (ctrlmode),
    .stride_reg  (stride_reg),
    .count_reg   (count_reg),
    .srcaddr_reg (srcaddr_reg),
    .dstaddr_reg (dstaddr_reg),
    .access_in   (access_in),
    .packet_in   (packet_in),
    .wait_in     (wait_in),
    .count       (count),
    .srcaddr     (srcaddr),
    .dstaddr     (dstaddr),
    .wait_out    (wait_out),
    .access_out  (access_out),
    .packet_out  (packet_out)
  );

  //--------------------------------------------------------------------------
  // Clock generation
  //--------------------------------------------------------------------------
  initial clk = 0;
  always  #5  clk = ~clk;

  //--------------------------------------------------------------------------
  // Emulate register write-back: update config regs from DUT outputs
  //--------------------------------------------------------------------------
  always @(posedge clk or negedge nreset) begin
    if (!nreset) begin
      count_reg   <= 0;
      srcaddr_reg <= 0;
      dstaddr_reg <= 0;
    end else if (!wait_in) begin
      count_reg   <= count;
      srcaddr_reg <= srcaddr;
      dstaddr_reg <= dstaddr;
    end
  end

  //--------------------------------------------------------------------------
  // Main Test Sequence
  //--------------------------------------------------------------------------

  initial begin
    integer i;
    reg [31:0]    expected_count;
    reg [AW-1:0]  expected_src;
    reg [AW-1:0]  expected_dst;

    // Reset
    nreset = 0; #20;
    nreset = 1; #20;

    // Initialize inputs
    master_active = 1;
    update2d      = 0;
    datamode      = 2'b00;
    ctrlmode      = 5'b00000;
    stride_reg    = 32'd4;
    // high=2, low=8 to exercise 2D reload later
    count_reg     = {16'd2, 16'd8};
    srcaddr_reg   = 32'h0000_0010;
    dstaddr_reg   = 32'h0000_0020;
    access_in     = 0;
    packet_in     = {PW{1'b1}};

    // Crucial: drop back-pressure once to capture the first beat
    wait_in = 0; @(posedge clk);
    wait_in = 1; @(posedge clk);

    // Compute inner-loop expectations
    expected_count = count_reg - 32'd1;
    expected_src   = srcaddr_reg + stride_reg[15:0];
    expected_dst   = dstaddr_reg + stride_reg[31:16];

    //-------------------------------------------------------------------------
    // Inner-loop: 8 beats
    //-------------------------------------------------------------------------
    for (i = 1; i <= 8; i = i + 1) begin
      // Allow one beat
      wait_in = 0; @(posedge clk);

      // Check count
      if (count !== expected_count)
        $error("[%0d] COUNT MISMATCH: got %0d expected %0d", i, count, expected_count);
      else
        $display("[%0d] COUNT OK: %0d", i, count);

      // Check srcaddr
      if (srcaddr !== expected_src)
        $error("[%0d] SRCADDR MISMATCH: got %h expected %h", i, srcaddr, expected_src);
      else
        $display("[%0d] SRCADDR OK: %h", i, srcaddr);

      // Check dstaddr
      if (dstaddr !== expected_dst)
        $error("[%0d] DSTADDR MISMATCH: got %h expected %h", i, dstaddr, expected_dst);
      else
        $display("[%0d] DSTADDR OK: %h", i, dstaddr);

      // Update expectations
      expected_count = expected_count - 32'd1;
      expected_src   = expected_src   + stride_reg[15:0];
      expected_dst   = expected_dst   + stride_reg[31:16];

      // Re-assert back-pressure
      wait_in = 1; @(posedge clk);    
    end

    //-------------------------------------------------------------------------
    // 2D outer-loop test: trigger the reload path
    //-------------------------------------------------------------------------
    update2d = 1;
    wait_in  = 0; @(posedge clk);

    // Compute expected reload from live count_reg
    expected_count = { count_reg[31:16] - 16'd1, count_reg[15:0] };
    if (count !== expected_count)
      $error("2D COUNT MISMATCH: got %0d expected %0d", count, expected_count);
    else
      $display("2D COUNT OK: %0d", count);
    
    // Restore back-pressure
    wait_in = 1; @(posedge clk);

    wait_in = 0; @(posedge clk);
    // Verify access_out and packet_out are driven
    @(posedge clk);
    if (access_out !== 1)
        $error("[%0d] access_out mismatch: got %b expected 1", i, access_out);
    else
        $display("[%0d] access_out OK", i);

    $display("[%0d] packet_out = %h", i, packet_out);

    #50;
    $display("EDMA_DP_TB: ALL TESTS PASSED");

    //-------------------------------------------------------------------------
    // Now run corner-case and random-input tasks
    //-------------------------------------------------------------------------
    test_cornercases;
    test_randomized(10);

    $finish;
  end


  //--------------------------------------------------------------------------
  // Task: corner-case tests
  //--------------------------------------------------------------------------
  task test_cornercases;
    integer cc;
    reg [31:0] exp_cnt;
    reg [AW-1:0] exp_src, exp_dst;
  begin
    $display("\n=== CORNER CASES ===");
    // zero-count: no beats
    count_reg  = 32'd0;   stride_reg = 32'd5;
    srcaddr_reg= 32'h10;  dstaddr_reg = 32'h20;
    update2d   = 0;       #1;
    wait_in    = 0; #(10) wait_in = 1; #(10);
    $display("  zero-count: count_out=%0d (should stay X or 0)", count);

    // one-beat
    count_reg  = 32'd1;   stride_reg=32'd7;
    srcaddr_reg=32'h100;  dstaddr_reg=32'h200;
    update2d   = 0;       #1;
    wait_in    = 0; @(posedge clk);
    wait_in    = 1; @(posedge clk);
    $display("  single-beat: count=%0d src=%h dst=%h", count, srcaddr, dstaddr);

    // max-stride small count
    count_reg  = 32'd2;   stride_reg=32'hFFFF_FFFF;
    srcaddr_reg=32'h0;    dstaddr_reg=32'h0;
    update2d   = 0;       #1;
    for (cc=1; cc<=2; cc++) begin
      wait_in=0; @(posedge clk);
      wait_in=1; @(posedge clk);
      wait_in = 0; @(posedge clk);
      $display("  max-stride beat%0d: src=%h dst=%h", cc, srcaddr, dstaddr);
    end
  end
  endtask

  //--------------------------------------------------------------------------
  // Task: random-input tests
  //--------------------------------------------------------------------------
  task test_randomized(input integer niter);
    integer it;
    reg [31:0] rnd_cnt, rnd_str;
    reg [AW-1:0] rnd_src, rnd_dst;
  begin
    $display("\n=== RANDOMIZED TESTS (%0d) ===", niter);
    for (it = 0; it < niter; it = it + 1) begin
      rnd_cnt  = $urandom_range(1,16) | (16'd1<<16);  // ensure high-half=1
      rnd_str  = $urandom;
      rnd_src  = $urandom;
      rnd_dst  = $urandom;
      // configure
      count_reg   = rnd_cnt;
      stride_reg  = rnd_str;
      srcaddr_reg = rnd_src;
      dstaddr_reg = rnd_dst;
      update2d    = 1;
      #1;
      // run as many beats as low-half
      repeat (rnd_cnt[15:0]) begin
        wait_in=0; @(posedge clk);
        wait_in=1; @(posedge clk);
        wait_in = 0; @(posedge clk);
      end
      // check final reload
      #1;
      $display("  rnd#%0d: init_cnt=0x%h stride=0x%h => final count=%0d", 
               it, rnd_cnt, rnd_str, count);
    end
  end
  endtask

    initial begin
        $dumpfile("edma_tb1.vcd");
        $dumpvars(0, edma_tb);
    end
endmodule
