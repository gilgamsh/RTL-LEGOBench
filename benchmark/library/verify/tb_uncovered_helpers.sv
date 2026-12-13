module tb_uncovered_helpers;
  logic clk = 0;
  always #5 clk = ~clk;

  logic [3:0] mux_in0 = 4'ha, mux_in1 = 4'h5, mux_in2 = 4'h3;
  logic mux_sel0 = 0, mux_sel1 = 0, mux_sel2 = 0;
  wire [3:0] mux_out;
  oh_mux3_edma_0008 #(.DW(4)) mux (
    .sel0(mux_sel0), .sel1(mux_sel1), .sel2(mux_sel2),
    .in0(mux_in0), .in1(mux_in1), .in2(mux_in2), .out(mux_out)
  );

  logic ep_direction_in = 1, ep_setup = 0, ep_success = 0;
  logic [6:0] ep_cnt = 0;
  wire ep_toggle, ep_bank_usb, ep_bank_in, ep_bank_out, ep_in_data_valid;
  wire [1:0] ep_handshake;
  logic ep_ctrl_dir_in = 1;
  wire [15:0] ep_ctrl_rd_data;
  logic [15:0] ep_ctrl_wr_data = 0;
  logic [1:0] ep_ctrl_wr_en = 0;
  usb_ep_banked endpoint (
    .clk(clk), .direction_in(ep_direction_in), .setup(ep_setup),
    .success(ep_success), .cnt(ep_cnt), .toggle(ep_toggle),
    .bank_usb(ep_bank_usb), .handshake(ep_handshake),
    .bank_in(ep_bank_in), .bank_out(ep_bank_out),
    .in_data_valid(ep_in_data_valid), .ctrl_dir_in(ep_ctrl_dir_in),
    .ctrl_rd_data(ep_ctrl_rd_data), .ctrl_wr_data(ep_ctrl_wr_data),
    .ctrl_wr_en(ep_ctrl_wr_en)
  );

  assert_never safe_never(.clk(clk), .reset_(1'b1), .test(1'b0));
  assert_always safe_always(.clk(clk), .reset_(1'b1), .test(1'b1));
  assert_impl safe_impl(
    .clk(clk), .reset_(1'b1), .antedecent(1'b1), .consequent(1'b1)
  );
  assert_no_x safe_known(.clk(clk), .reset_(1'b1), .test(1'b0));

  task automatic ctrl_write(input direction, input [15:0] data, input [1:0] enables);
    begin
      @(negedge clk);
      ep_ctrl_dir_in = direction;
      ep_ctrl_wr_data = data;
      ep_ctrl_wr_en = enables;
      @(posedge clk); #1;
      ep_ctrl_wr_en = 0;
    end
  endtask

  initial begin
    #1;
    if (mux_out !== 0) $fatal(1, "one-hot mux zero-select mismatch");
    mux_sel0 = 1; #1;
    if (mux_out !== 4'ha) $fatal(1, "one-hot mux input0 mismatch");
    mux_sel0 = 0; mux_sel1 = 1; #1;
    if (mux_out !== 4'h5) $fatal(1, "one-hot mux input1 mismatch");
    mux_sel2 = 1; #1;
    if (mux_out !== (4'h5 | 4'h3))
      $fatal(1, "one-hot mux multi-select OR mismatch");
    mux_sel1 = 0; mux_sel2 = 0;

    // Initialize shared setup/OUT state and the dual IN banks, then arm bank zero.
    ctrl_write(1'b0, 16'h0024, 2'b01);
    ctrl_write(1'b1, 16'h0020, 2'b01);
    ctrl_write(1'b1, {1'b0, 7'd4, 8'b0}, 2'b10);
    ctrl_write(1'b1, 16'h0001, 2'b01);
    ep_ctrl_dir_in = 1;
    #1;
    if (ep_handshake !== 2'b00 || ep_bank_in !== 1'b1 || ep_bank_usb !== 0)
      $fatal(1, "banked endpoint failed to arm first IN bank hs=%b bank_in=%b bank_usb=%b rd=%h",
             ep_handshake, ep_bank_in, ep_bank_usb, ep_ctrl_rd_data);
    @(negedge clk); ep_success = 1;
    @(posedge clk); #1; ep_success = 0;
    if (ep_handshake !== 2'b10 || ep_bank_usb !== 1'b1)
      $fatal(1, "banked endpoint failed to consume first IN bank");

    // OUT software arm must clear after a successful USB transaction.
    ctrl_write(1'b0, 16'h0020, 2'b01);
    ctrl_write(1'b0, 16'h0001, 2'b01);
    ep_direction_in = 0;
    #1;
    if (ep_handshake !== 2'b00)
      $fatal(1, "banked endpoint failed to ACK armed OUT buffer");
    @(negedge clk); ep_success = 1; ep_cnt = 7'd9;
    @(posedge clk); #1; ep_success = 0;
    if (ep_handshake !== 2'b10 || ep_ctrl_rd_data[0] !== 1'b0)
      $fatal(1, "banked endpoint did not retire OUT buffer");

    repeat (2) @(posedge clk);
    $display("previously uncovered helpers PASS");
    $finish;
  end
endmodule
