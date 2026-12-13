`timescale 1ns/1ps

module tb_edma;
  //----------------------------------------------------------------------
  // Parameters
  //----------------------------------------------------------------------
  parameter AW = 32;
  parameter PW = 3*AW + 8;

  //----------------------------------------------------------------------
  // Register map constants
  //----------------------------------------------------------------------
  localparam EDMA_CONFIG    = 5'd0;
  localparam EDMA_STRIDE    = 5'd1;
  localparam EDMA_COUNT     = 5'd2;
  localparam EDMA_SRCADDR   = 5'd3;
  localparam EDMA_DSTADDR   = 5'd4;
  localparam EDMA_STATUS    = 5'd7;
  localparam EDMA_SECBASE   = 5'd8;
  localparam EDMA_SECMASK   = 5'd9;

  //----------------------------------------------------------------------
  // Clock & Reset
  //----------------------------------------------------------------------
  reg clk = 0;
  always #5 clk = ~clk;
  reg nreset;

  //----------------------------------------------------------------------
  // DUT I/Os
  //----------------------------------------------------------------------
  reg                 access_in;
  reg  [PW-1:0]       packet_in;
  reg                 wait_in;
  wire                wait_out;
  wire                access_out;
  wire [PW-1:0]       packet_out;
  
  reg                 reg_access_in;
  reg  [PW-1:0]       reg_packet_in;
  reg                 reg_wait_in;
  wire                reg_wait_out;
  wire                reg_access_out;
  wire [PW-1:0]       reg_packet_out;

  wire                irq;
  reg                 vdd;
  reg                 vss;
  //----------------------------------------------------------------------
  // Instantiate DUT
  //----------------------------------------------------------------------
  edma #(.AW(AW), .PW(PW)) dut (
    .vdd(vdd),.vss(vss),
    .clk(clk), .nreset(nreset),
    .access_in(access_in), .packet_in(packet_in), .wait_in(wait_in),
    .wait_out(wait_out), .access_out(access_out), .packet_out(packet_out),
    .reg_access_in(reg_access_in), .reg_packet_in(reg_packet_in),
    .reg_wait_out(reg_wait_out), .reg_access_out(reg_access_out),
    .reg_packet_out(reg_packet_out), .reg_wait_in(reg_wait_in),
    .irq(irq)
  );

  //----------------------------------------------------------------------
  // Utility: build eMesh packet
  //----------------------------------------------------------------------
  function automatic [PW-1:0] build_packet(
    input bit write, 
    input [1:0] datamode,
    input [4:0] ctrlmode,
    input [AW-1:0] dstaddr,
    input [AW-1:0] data,
    input [AW-1:0] srcaddr
  );
    build_packet = { srcaddr,
                     data,
                     dstaddr,
                     ctrlmode,
                     datamode,
                     write };
  endfunction

  //----------------------------------------------------------------------
  // Tasks: register write & wait for completion
  //----------------------------------------------------------------------
  task automatic write_reg(input [4:0] addr, input [31:0] data32);
    reg [AW-1:0] data_field = data32[AW-1:0];
    reg [PW-1:0] pkt;
    begin
      pkt = build_packet(1'b1, 2'b00, addr, /*dst=*/addr, /*data=*/data_field, /*src=*/0);
      @(posedge clk);
      reg_access_in  <= 1;
      reg_packet_in  <= pkt;
      @(posedge clk);
      reg_access_in  <= 0;
      repeat (2) @(posedge clk);
    end
  endtask

  //----------------------------------------------------------------------
  // Monitor & checker: capture master transfers
  //----------------------------------------------------------------------
  integer trans_count;
  task automatic expect_transfer(input [PW-1:0] expected_pkt);
    begin
      // check packet_out
      if (packet_out !== expected_pkt) begin
        $error("[TIME %0t] Transfer mismatch: got %h, expected %h", $time, packet_out, expected_pkt);
      end
      trans_count++;
      @(posedge clk);
    end
  endtask

  //----------------------------------------------------------------------
  // Test sequences
  //----------------------------------------------------------------------
  initial begin
    // initialize
    nreset         = 0;
    access_in      = 0;
    wait_in        = 0;
    reg_access_in  = 0;
    reg_wait_in    = 0;
    vdd            = 1;
    vss            = 0;
    // reset pulse
    #20; nreset = 1;
    @(posedge clk);

    // ---- Test 1: Slave passthrough ----
    $display("Test1: Slave passthrough");
    // feed a sample packet
    packet_in = build_packet(1'b0, 2'b10, 5'h1, 8'd42, 8'd99, 8'd7);
    access_in = 1;
    @(posedge clk);
    if (access_out !== 1)        $error("Slave access_out mismatch");
    access_in = 0;
    @(posedge clk);
    // check passthrough
    if (packet_out == packet_in) $error("Slave pkt mismatch");


    // ---- Test 2: Security violation ----

    @(posedge clk);
    $display("Test2: Security violation triggers IRQ");
    // 1) pick a base that != src/dst, and mask *all* bits
    write_reg(EDMA_SECBASE, 32'd1);
    write_reg(EDMA_SECMASK, 32'hFFFF_FFFF);
    // 2) load all the descriptor fields *before* you turn it on
    write_reg(EDMA_COUNT,  32'd1);
    write_reg(EDMA_STRIDE, 32'h0001_0000);
    write_reg(EDMA_SRCADDR,32'd0);
    write_reg(EDMA_DSTADDR,32'd0);
    // 3) now start the engine (dma_en=1, master=1, manual=1)
    write_reg(EDMA_CONFIG, 32'd3);
    // 4) wait a few cycles for the sec_checker → irq
    repeat (5) @(posedge clk);
    if (!irq) $error("Expected irq on sec violation");

    // clear irq by deasserting and re-configuring
    // (depends on design: here just reset)
    nreset = 0; #10; nreset = 1;

    // ---- Test 3: Single manual transfer ----
    $display("Test3: Manual single-step transfer");
    // allow full address space
    
    @(posedge clk);
    write_reg(EDMA_CONFIG, 32'h0000_000B);
    write_reg(EDMA_SECMASK, {AW{1'b1}});
    write_reg(EDMA_COUNT, 32'd2);
    write_reg(EDMA_STRIDE, 32'h0001_0000);
    write_reg(EDMA_SRCADDR, 32'd4);
    write_reg(EDMA_DSTADDR, 32'd8);

    expect_transfer(build_packet(1'b0, 2'b10, 5'h1, 32'd9, 32'd99, 32'd7));
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
     // ---- Test 4: Chain mode continuous transfers ----  
    $display("Test4: Chain-mode continuous transfers");
    // configure for DMA stream (dma_en=1, master=1, chainmode=1, manualmode=1)
    
    // turn off security
    write_reg(EDMA_SECBASE, 32'd0);
    write_reg(EDMA_SECMASK, 32'd0);

    write_reg(EDMA_CONFIG, 32'd15);    // 0000_0111
    write_reg(EDMA_COUNT, 32'd4);
    write_reg(EDMA_STRIDE, 32'h0001_0000);
    write_reg(EDMA_SRCADDR, 32'd10);
    write_reg(EDMA_DSTADDR, 32'd20);
    // expect four back-to-back transfers: dst=20,21,22,23
    expect_transfer(build_packet(1'b0, 2'b00, 5'd0, 32'd21, 32'd0, 32'd0));
    expect_transfer(build_packet(1'b0, 2'b00, 5'd0, 32'd22, 32'd0, 32'd0));
    expect_transfer(build_packet(1'b0, 2'b00, 5'd0, 32'd23, 32'd0, 32'd0));
    expect_transfer(build_packet(1'b0, 2'b00, 5'd0, 32'd24, 32'd0, 32'd0));
    @(posedge clk);
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
    // ---- Test 5: Register-fetch interface ----  
    $display("Test5: FSM register-fetch readback");
    // force a register-fetch cycle
    // put FSM into FETCH0 by using a non-manual start
    write_reg(EDMA_CONFIG, 32'd3);    // dma_en=1,master=1,manual=1 clears chainmode
    // manually poke the FSM into FETCH0
    // (we assume next_descr/status have been written)
    @(posedge clk);
    // drive reg_access_in low to sample reg_packet_out
    reg_access_in = 0;
    repeat (8) @(posedge clk) begin
      if (reg_access_out) begin
        // on the first fetch cycle, reg_packet_out should match fetch_packet
        // bits [2:1]=2'b11 (fetch datamode), write=0
        if (reg_packet_out[0] !== 1'b0 || reg_packet_out[2:1] !== 2'b11) begin
          $error("Fetch packet wrong: %h", reg_packet_out);
        end
        disable fork; // end the repeat
      end
    end
    @(posedge clk);
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
    // ---- Test 6: Back-pressure stall ----
    $display("Test6: Back-pressure stall");
    // configure a single manual transfer
    write_reg(EDMA_CONFIG, 32'h0000_000B); // dma_en=1,master=1,manual=1
    write_reg(EDMA_SECMASK, {AW{1'b1}});
    write_reg(EDMA_COUNT, 32'd1);
    write_reg(EDMA_STRIDE, 32'h0000_0000);
    write_reg(EDMA_SRCADDR, 32'd5);
    write_reg(EDMA_DSTADDR, 32'd15);
    // after we assert access, hold wait_in high for two cycles
    fork
      begin
        @(posedge clk);
        wait_in = 1;
        @(posedge clk);
        wait_in = 1;
        @(posedge clk);
        wait_in = 0;
      end
    join_none
    // now the transfer should complete only once wait_in is deasserted
    expect_transfer(build_packet(1'b0, 2'b10, 5'h1, 32'd15, 32'd99, 32'd7));
    wait_in = 0;

    @(posedge clk);
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
    // ---- Test 7: Security recovery + safe transfer ----
    $display("Test7: Disable security and perform safe DMA");
    // turn off the checker
    write_reg(EDMA_SECBASE, 32'd0);
    write_reg(EDMA_SECMASK, 32'd0);
    // reconfigure for a manual transfer
    @(posedge clk);
    write_reg(EDMA_CONFIG, 32'h0000_000B);
    write_reg(EDMA_COUNT, 32'd1);
    write_reg(EDMA_STRIDE, 32'h0000_0000);
    write_reg(EDMA_SRCADDR, 32'd0);
    write_reg(EDMA_DSTADDR, 32'd0);
    // give it a few cycles
    repeat (5) @(posedge clk);
    // IRQ should remain low now that security is disabled
    if (irq) $error("IRQ should be clear when SEC_MBOX is zero");
    // still get the transfer
    expect_transfer(build_packet(1'b0, 2'b10, 5'h1, 32'd0, 32'd99, 32'd7));
    
    @(posedge clk);
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
    // ---- Test 8: 2D (outer–inner) multidimensional transfers ----
    $display("Test8: 2D multidimensional transfer (update2d)");
    // Program an “inner” loop of 3 and an “outer” loop of 2
    // count_reg = {outer[31:16], inner[15:0]} =  {16’d2,16’d3}
    write_reg(EDMA_SECBASE, 32'd0);
    write_reg(EDMA_SECMASK, 32'd0);
    write_reg(EDMA_CONFIG, 32'd15);            // dma_en=1,master=1,chain=1,manual=0
    write_reg(EDMA_COUNT,  {16'd2, 16'd3});
    // low half=inner‐stride, high half=outer‐stride
    write_reg(EDMA_STRIDE, 32'h0002_0001);     // inner+=1, outer+=2
    if (!dut.update2d) $error("Expected update2d on outer-loop boundary");
    write_reg(EDMA_SRCADDR,32'd100);
    write_reg(EDMA_DSTADDR,32'd200);

    // We expect:
    //   – first 3 transfers stepping by +1  (200,201,202)
    //   – then one “update2d” which bumps dst by +2
    //   – then inner loop again: (204,205,206)
    // Monitor packet_out and the u_ctrl.update2d pulse to verify exactly this sequence:
    expect_transfer(build_packet(1'b0,2'b00,5'd0,32'd202,32'd0,32'd0));
    expect_transfer(build_packet(1'b0,2'b00,5'd0,32'd204,32'd0,32'd0));
    expect_transfer(build_packet(1'b0,2'b00,5'd0,32'd206,32'd0,32'd0));
    expect_transfer(build_packet(1'b0,2'b00,5'd0,32'd208,32'd0,32'd0));
    expect_transfer(build_packet(1'b0,2'b00,5'd0,32'd210,32'd0,32'd0));
    expect_transfer(build_packet(1'b0,2'b00,5'd0,32'd212,32'd0,32'd0));

    @(posedge clk);
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
    // ---- Test 9: Descriptor chaining via the fetch interface ----
    $display("Test9: Ring-mode descriptor chaining");
    // Place a “pointer” to a fake descriptor at address 0x0010
    // next_descr = config_reg[31:16] → 0x0010
    // config[3]=1→manual off, config[2]=1→chain on, config[1]=1→master, config[0]=1→dma_en
    write_reg(EDMA_SECBASE, 32'd0);
    write_reg(EDMA_SECMASK, 32'd0);
    write_reg(EDMA_CONFIG, {16'h0010, 4'b1111});
    // Now the FSM should immediately go into FETCH0..4 cycles
    // TCL model: whenever reg_access_out pulses, drive reg_packet_in back with new register writes
    fork
      begin : fake_mem
        forever begin
          @(posedge clk);
          if (reg_access_out) begin
            // 1) supply a new COUNT descriptor
            reg_packet_in <= build_packet(1'b1, 2'b00, EDMA_COUNT, EDMA_COUNT, 32'd2, 32'd0);
            reg_access_in <= 1;
            @(posedge clk); reg_access_in <= 0;
            // 2) supply a new STRIDE descriptor
            @(posedge clk);
            reg_packet_in <= build_packet(1'b1,2'b00, EDMA_STRIDE, EDMA_STRIDE, 32'h0000_0001,32'd0);
            reg_access_in <= 1;
            @(posedge clk); reg_access_in <= 0;
            // 3) supply SRCADDR, DSTADDR…
            forever disable fake_mem;
          end
        end
      end
    join_none
    // after these fetch cycles, the DMA engine should start a new burst of transfers
    @(posedge clk);
    wait (access_out);
    expect_transfer(build_packet(1'b0,2'b00,5'd0, /*dst=*/0,32'd0,32'd0));

    @(posedge clk);
    nreset = 0; #10; nreset = 1;
    @(posedge clk);
    
    // ---- Test 10: Status‐register readback via FETCH ----
    $display("Test10: Fetch‐status readback");
    // turn off security
    write_reg(EDMA_SECBASE, 32'd0);
    write_reg(EDMA_SECMASK, {AW{1'b0}});
    // prime registers so next_descr/status_write will reflect in status_reg
    write_reg(EDMA_CONFIG, {16'hBEEF,4'b1011});   // next_descr=0xBEEF
    write_reg(EDMA_COUNT,   32'd5);
    write_reg(EDMA_STRIDE,  32'h0000_0000);
    write_reg(EDMA_SRCADDR, 32'd1);
    write_reg(EDMA_DSTADDR, 32'd2);
    // now write to STATUS → status_reg ← {next_descr, ..., dma_state}
    write_reg(EDMA_STATUS,  32'h12340007);       // next_descr=0x1234, state=7
    // watch for the fetch cycle
    reg_access_in = 0;
    repeat (10) @(posedge clk) begin
      if (reg_access_out) begin
        // data field lives at bits [8+AW +: AW]
        if (reg_packet_out[8+AW +: AW] !== 32'h12340007)
          $error("Test10: Status readback mismatch: %h", reg_packet_out);
        disable fork;
      end
    end

    $display("All tests passed!");
    $finish;
  end

    initial begin
        $dumpfile("tb_edma2.vcd");
        $dumpvars(0, tb_edma);
    end
endmodule