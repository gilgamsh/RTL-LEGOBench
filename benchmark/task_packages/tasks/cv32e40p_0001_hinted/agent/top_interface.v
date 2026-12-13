module cv32e40p_load_store_unit #(parameter PULP_OBI=0) (
 input logic clk,input logic rst_n, output logic data_req_o,input logic data_gnt_i,input logic data_rvalid_i,input logic data_err_i,input logic data_err_pmp_i,
 output logic [31:0] data_addr_o,output logic data_we_o,output logic [3:0] data_be_o,output logic [31:0] data_wdata_o,input logic [31:0] data_rdata_i,
 input logic data_we_ex_i,input logic [1:0] data_type_ex_i,input logic [31:0] data_wdata_ex_i,input logic [1:0] data_reg_offset_ex_i,input logic data_load_event_ex_i,input logic [1:0] data_sign_ext_ex_i,
 output logic [31:0] data_rdata_ex_o,input logic data_req_ex_i,input logic [31:0] operand_a_ex_i,input logic [31:0] operand_b_ex_i,input logic addr_useincr_ex_i,input logic data_misaligned_ex_i,
 output logic data_misaligned_o,input logic [5:0] data_atop_ex_i,output logic [5:0] data_atop_o,output logic p_elw_start_o,output logic p_elw_finish_o,output logic lsu_ready_ex_o,output logic lsu_ready_wb_o,output logic busy_o,
 output logic [15:0] store_count,output logic [15:0] load_count,output logic [15:0] misaligned_count,output logic [15:0] atomic_count,output logic [15:0] stall_count
);
endmodule
