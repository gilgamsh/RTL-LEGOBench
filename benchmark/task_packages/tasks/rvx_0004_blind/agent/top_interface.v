module rvx #(
  parameter CLOCK_FREQUENCY = 50000000,
  parameter UART_BAUD_RATE = 9600,
  parameter MEMORY_SIZE = 8192,
  parameter MEMORY_INIT_FILE = "",
  parameter BOOT_ADDRESS = 32'h00000000,
  parameter GPIO_WIDTH = 1,
  parameter SPI_NUM_CHIP_SELECT = 1
) (
  input wire clock, input wire reset, input wire halt, input wire uart_rx,
  output wire uart_tx, input wire [GPIO_WIDTH-1:0] gpio_input,
  output wire [GPIO_WIDTH-1:0] gpio_oe,
  output wire [GPIO_WIDTH-1:0] gpio_output, output wire sclk, output wire pico,
  input wire poci, output wire [SPI_NUM_CHIP_SELECT-1:0] cs
);
endmodule
