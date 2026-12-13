`timescale 1ns/1ps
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

  initial begin
    #1 rst_n=0; #1;
    if ({load_count,store_count,stall_count,misaligned_count,atomic_count} !== 0) $fatal(1,"reset counters");
    @(negedge clk); rst_n=1; data_req_ex_i=1; data_gnt_i=0; data_we_ex_i=0;
    operand_a_ex_i=32'h1000; operand_b_ex_i=0;
    @(posedge clk); #1;
    if (load_count !== 1 || store_count !== 0 || stall_count !== 1 ||
        data_req_o !== 1 || data_addr_o !== 32'h1000) $fatal(1,"load request and stall");
    $display("cv32e40p_0001 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
