module usb_cdc #(
  parameter VENDORID=16'h0000, parameter PRODUCTID=16'h0000,
  parameter CHANNELS=1, parameter IN_BULK_MAXPACKETSIZE=8,
  parameter OUT_BULK_MAXPACKETSIZE=8, parameter BIT_SAMPLES=4,
  parameter USE_APP_CLK=0, parameter APP_CLK_FREQ=12
) (
  input clk_i, input rstn_i, input app_clk_i,
  output [8*CHANNELS-1:0] out_data_o, output [CHANNELS-1:0] out_valid_o,
  input [CHANNELS-1:0] out_ready_i, input [8*CHANNELS-1:0] in_data_i,
  input [CHANNELS-1:0] in_valid_i, output [CHANNELS-1:0] in_ready_o,
  output [10:0] frame_o, output configured_o, output dp_pu_o,
  output tx_en_o, output dp_tx_o, output dn_tx_o, input dp_rx_i, input dn_rx_i
);
endmodule
