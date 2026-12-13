module edma #(parameter AW=32, parameter PW=(3*AW+8)) (
 input logic vdd,input logic vss,input logic clk,input logic nreset,output logic irq,
 input logic access_in,input logic [PW-1:0] packet_in,output logic wait_out,output logic access_out,output logic [PW-1:0] packet_out,input logic wait_in,
 input logic reg_access_in,input logic [PW-1:0] reg_packet_in,output logic reg_wait_out,output logic reg_access_out,output logic [PW-1:0] reg_packet_out,input logic reg_wait_in
);
endmodule
