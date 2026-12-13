module tb;
  logic clk = 0, rst_n = 1;
  always #5 clk = ~clk;

  logic data_req_o, data_gnt_i = 0, data_rvalid_i = 0;
  logic data_err_i = 0, data_err_pmp_i = 0, data_we_o;
  logic [31:0] data_addr_o, data_wdata_o, data_rdata_i = 0;
  logic [31:0] data_rdata_ex_o;
  logic [3:0] data_be_o;
  logic data_we_ex_i = 0;
  logic [1:0] data_type_ex_i = 0, data_reg_offset_ex_i = 0;
  logic [1:0] data_sign_ext_ex_i = 0;
  logic [31:0] data_wdata_ex_i = 0;
  logic data_load_event_ex_i = 0, data_req_ex_i = 0;
  logic [31:0] operand_a_ex_i = 0, operand_b_ex_i = 0;
  logic addr_useincr_ex_i = 0, data_misaligned_ex_i = 0;
  logic data_misaligned_o;
  logic [5:0] data_atop_ex_i = 0, data_atop_o;
  logic p_elw_start_o, p_elw_finish_o;
  logic lsu_ready_ex_o, lsu_ready_wb_o, busy_o;
  logic [15:0] store_count, load_count, misaligned_count;
  logic [15:0] atomic_count, stall_count;

  cv32e40p_load_store_unit dut (.*);

  task automatic respond;
    begin
      @(negedge clk); data_rvalid_i = 1;
      @(posedge clk); #1; data_rvalid_i = 0;
    end
  endtask

  initial begin
    if (dut.PULP_OBI != 0) $fatal(1, "PULP_OBI default mismatch");
    #1 rst_n = 0;
    #1;
    if ({store_count, load_count, misaligned_count, atomic_count, stall_count} !== 0)
      $fatal(1, "counter asynchronous reset failed");
    @(negedge clk); rst_n = 1;

    // Delayed-grant word store: every request cycle counts as a store and
    // each ungranted cycle counts as a stall, matching the original harness.
    data_req_ex_i = 1; data_we_ex_i = 1; data_type_ex_i = 0;
    operand_a_ex_i = 32'h00001001; data_wdata_ex_i = 32'haabbccdd;
    #1;
    if (!data_req_o || data_addr_o !== 32'h00001001 || !data_we_o ||
        data_be_o !== 4'b1110 || data_wdata_o !== 32'hbbccddaa ||
        !data_misaligned_o || lsu_ready_ex_o || !busy_o)
      $fatal(1, "word-store address phase mismatch");
    repeat (3) @(posedge clk);
    @(negedge clk); data_gnt_i = 1;
    #1;
    if (!lsu_ready_ex_o) $fatal(1, "grant did not make EX ready");
    @(posedge clk); #1;
    data_req_ex_i = 0; data_we_ex_i = 0; data_gnt_i = 0;
    if (!busy_o || lsu_ready_wb_o)
      $fatal(1, "accepted transaction was not tracked");
    respond();
    #1;
    if (busy_o || !lsu_ready_wb_o)
      $fatal(1, "response did not retire transaction");

    // Byte load at offset one, including sign extension and load-event pulse.
    @(negedge clk);
    data_req_ex_i = 1; data_we_ex_i = 0; data_type_ex_i = 2;
    operand_a_ex_i = 32'h00002001; data_sign_ext_ex_i = 1;
    data_load_event_ex_i = 1; data_gnt_i = 1;
    #1;
    if (data_be_o !== 4'b0010 || !p_elw_start_o || data_misaligned_o)
      $fatal(1, "byte-load request mismatch");
    @(posedge clk); #1;
    data_req_ex_i = 0; data_gnt_i = 0; data_load_event_ex_i = 0;
    @(negedge clk); data_rdata_i = 32'h00008000; data_rvalid_i = 1;
    #1;
    if (data_rdata_ex_o !== 32'hffffff80 || !p_elw_finish_o)
      $fatal(1, "byte-load response mismatch %h", data_rdata_ex_o);
    @(posedge clk); #1; data_rvalid_i = 0;
    if (data_rdata_ex_o !== 32'hffffff80)
      $fatal(1, "read result was not retained");

    // Address increment, halfword misalignment detection, then an explicit
    // second-phase misaligned atomic store.
    @(negedge clk);
    addr_useincr_ex_i = 1; operand_a_ex_i = 32'h3000;
    operand_b_ex_i = 3; data_type_ex_i = 1; data_req_ex_i = 1;
    #1;
    if (data_addr_o !== 32'h3003 || !data_misaligned_o || data_be_o !== 4'b1000)
      $fatal(1, "halfword address/increment mismatch");

    data_req_ex_i = 1; data_we_ex_i = 1; data_misaligned_ex_i = 1;
    data_atop_ex_i = 6'b000001; data_gnt_i = 1;
    #1;
    if (data_addr_o !== 32'h3000 || data_be_o !== 4'b0001 ||
        data_atop_o !== 6'b000001 || data_misaligned_o)
      $fatal(1, "misaligned atomic phase mismatch");
    @(posedge clk); #1;
    data_req_ex_i = 0; data_we_ex_i = 0; data_misaligned_ex_i = 0;
    data_atop_ex_i = 0; data_gnt_i = 0; addr_useincr_ex_i = 0;
    respond();

    if (store_count !== 16'd5 || load_count !== 16'd1 ||
        misaligned_count !== 16'd1 || atomic_count !== 16'd1 ||
        stall_count !== 16'd3)
      $fatal(1, "counter mismatch %0d %0d %0d %0d %0d",
             store_count, load_count, misaligned_count, atomic_count, stall_count);

    @(negedge clk);
    data_req_ex_i = 1; data_we_ex_i = 0; data_gnt_i = 1;
    @(posedge clk); #1;
    data_req_ex_i = 0; data_gnt_i = 0;
    if (!busy_o) $fatal(1, "reset probe transaction was not outstanding");
    #2 rst_n = 0;
    #1;
    if ({store_count, load_count, misaligned_count, atomic_count, stall_count} !== 0 ||
        busy_o)
      $fatal(1, "mid-operation asynchronous reset failed");
    $display("cv32e40p_0001 functional PASS");
    $finish;
  end
endmodule
