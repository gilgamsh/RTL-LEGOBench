module usb (
 input logic clk_48, input logic rst_n, input logic rx_j, input logic rx_se0,
 output logic tx_en, output logic tx_j, output logic tx_se0,
 input logic [6:0] usb_address,
 output logic [3:0] endpoint, output logic direction_in, output logic setup,
 input logic data_toggle,
 output logic [7:0] data_out,
 input logic [7:0] data_in, input logic data_in_valid, input logic [1:0] handshake,
 output logic usb_rst, output logic transaction_active, output logic data_strobe, output logic success
);
endmodule
