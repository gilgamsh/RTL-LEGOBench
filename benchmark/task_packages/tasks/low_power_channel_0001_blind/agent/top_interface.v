module low_power_channel #(parameter DEPTH=8, parameter DATA_W=8)(input logic clk,input logic reset,input logic if_wakeup_i,input logic wr_valid_i,input logic [DATA_W-1:0] wr_payload_i,input logic wr_done_i,input logic rd_valid_i,input logic qreqn_i,output logic [DATA_W-1:0] rd_payload_o,output logic wr_flush_o,output logic qacceptn_o,output logic qactive_o);
endmodule
