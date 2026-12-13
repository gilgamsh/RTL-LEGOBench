/*
 * I2C simple interface
 * This module implements a basic I2C slave interface for reading/writing registers.
 */
module i2c_simple_interface #(
    parameter FILTER_LEN = 4,         // Length of input filter for SCL/SDA
    parameter DEV_ADDR = 7'h70        // 7-bit I2C device address
)
(
    input  wire       clk,            // System clock
    input  wire       rst,            // Asynchronous reset

    /*
     * I2C interface
     */
    input  wire       scl_i,          // I2C clock input (SCL)
    input  wire       sda_i,          // I2C data input (SDA)
    output wire       sda_o,          // I2C data output (SDA, open-drain)

    /*
     * Interface to the rest of the system
     * Simple register read/write interface.
     */
    input  wire [7:0] data_in,        // Data to be transmitted out (for READ)
    output reg read_write,            // 1 for read, 0 for write
    output reg  [7:0] addr_reg,       // Register address to be accessed
    output reg [7:0] data_out,        // Data to be written to a register
    output reg data_valid_toggle      // Toggle to indicate valid addr_reg, data_out, read_write
);

// State machine encoding for I2C protocol
localparam [4:0]
    STATE_IDLE         = 5'd0,        // Idle state, waiting for start condition
    STATE_ADDRESS      = 5'd1,        // Receiving address byte
    STATE_ACK          = 5'd2,        // Sending ACK after address
    STATE_ADDR_1       = 5'd3,        // Address byte, capture preparation
    STATE_ADDR_2       = 5'd4,        // Address byte, data capture
    STATE_ADDR_ACK     = 5'd5,        // Sending ACK after register address
    STATE_WRITE_1      = 5'd6,        // Write data byte, capture preparation
    STATE_WRITE_2      = 5'd7,        // Write data byte, data capture
    STATE_READ_1       = 5'd8,        // Read data byte, data send
    STATE_READ_2       = 5'd9;        // Read ACK bit from master

reg [4:0] state_reg;                  // Current state
reg [7:0] shift_reg;                  // Shift register for serial data
reg [3:0] bit_count_reg;              // Bit counter for byte transfers
reg [FILTER_LEN-1:0] scl_i_filter_reg;// Filter register for SCL input
reg [FILTER_LEN-1:0] sda_i_filter_reg;// Filter register for SDA input
reg scl_i_reg;                        // Filtered SCL value
reg sda_i_reg;                        // Filtered SDA value
reg sda_o_reg;                        // Output register for SDA

reg last_scl_i_reg;                   // Previous SCL value (for edge detection)
reg last_sda_i_reg;                   // Previous SDA value (for edge detection)

assign sda_o = sda_o_reg;             // Connect output register to output port

// Edge detection for SCL and SDA
wire scl_posedge;
wire scl_negedge;
wire sda_posedge;
wire sda_negedge;

assign scl_posedge = scl_i_reg && !last_scl_i_reg; // Rising edge of SCL
assign scl_negedge = !scl_i_reg && last_scl_i_reg; // Falling edge of SCL
assign sda_posedge = sda_i_reg && !last_sda_i_reg; // Rising edge of SDA
assign sda_negedge = !sda_i_reg && last_sda_i_reg; // Falling edge of SDA

// Start and stop condition detection
wire start_bit = sda_negedge && scl_i_reg;       // Start: SDA falls while SCL is high
wire stop_bit = sda_posedge && scl_i_reg;        // Stop: SDA rises while SCL is high

// Main state machine for I2C protocol
always @(posedge clk or posedge rst) begin
    if(rst) begin
        // Reset all registers
        state_reg <= STATE_IDLE;
        sda_o_reg <= 1'b1;
        bit_count_reg<=4'd0;
        addr_reg<= 8'd0;
        data_out <= 8'd0;
        read_write <= 1'b0;
        data_valid_toggle <= 1'b0;
    end 
    else begin
        if (start_bit) begin
            // Detected start condition: prepare to receive address
            sda_o_reg <= 1'b1;
            bit_count_reg <= 4'd7;
            state_reg <= STATE_ADDRESS;
            shift_reg<= 8'd0;
        end else if (stop_bit) begin
            // Detected stop condition: return to idle
            sda_o_reg <= 1'b1;
            state_reg <= STATE_IDLE;
        end else begin
            case (state_reg)
                STATE_IDLE: begin
                    // Idle: wait for start condition
                    sda_o_reg <= 1'b1;
                    state_reg <= STATE_IDLE;
                end
                STATE_ADDRESS: begin
                    // Receive address byte (7 bits address + R/W bit)
                    sda_o_reg <= 1'b1;
                    if (scl_posedge) begin
                        if (bit_count_reg > 0) begin
                            // Shift in address bits
                            bit_count_reg <= bit_count_reg-1;
                            shift_reg <= {shift_reg[6:0], sda_i_reg};
                            state_reg <= STATE_ADDRESS;
                        end else begin
                            // Last bit is R/W, check address match
                            read_write <= sda_i_reg;
                            if (shift_reg[6:0] == DEV_ADDR) begin
                                // Address matches, send ACK
                                state_reg <= STATE_ACK;
                            end else begin
                                // Address mismatch, go idle
                                state_reg <= STATE_IDLE;
                            end
                        end
                    end else begin
                        state_reg <= STATE_ADDRESS;
                    end
                end
                STATE_ACK: begin
                    // Send ACK bit after address
                    if (scl_negedge) begin
                        sda_o_reg <= 1'b0; // Drive SDA low for ACK
                        bit_count_reg <= 4'd7;
                        state_reg <= STATE_ADDR_1;
                    end else begin
                        state_reg <= STATE_ACK;
                    end
                end
                STATE_ADDR_1: begin
                    // Prepare to receive register address byte
                    if (scl_negedge) begin
                        sda_o_reg <= 1'b1; // Release SDA
                        state_reg <= STATE_ADDR_2;
                    end else begin
                        state_reg <= STATE_ADDR_1;
                    end
                end
                STATE_ADDR_2: begin
                    // Receive register address byte
                    sda_o_reg <= 1'b1;
                    if (scl_posedge) begin
                        // Shift in address bits
                        shift_reg <= {shift_reg[6:0], sda_i_reg};
                        if (bit_count_reg > 0) begin
                            bit_count_reg <= bit_count_reg-1;
                            state_reg <= STATE_ADDR_2;
                        end else begin
                            // Store register address
                            addr_reg <= {shift_reg[6:0], sda_i_reg}; 
                            state_reg <= STATE_ADDR_ACK;
                        end
                    end else begin
                        state_reg <= STATE_ADDR_2;
                    end
                end
                STATE_ADDR_ACK: begin
                    // Send ACK after register address
                    if (scl_negedge) begin
                        sda_o_reg <= 1'b0; // Drive SDA low for ACK
                        bit_count_reg <= 4'd7;
                        if (read_write) begin  // 1: read, 0: write
                            // Prepare for read: toggle data_valid to request data
                            data_valid_toggle <=~data_valid_toggle;
                            data_out <= 8'd0; // Reset data_out for read
                        end else begin
                            // Prepare for write: next state
                            state_reg <= STATE_WRITE_1;
                        end
                    end else if (scl_posedge) begin
                        if (read_write) begin
                            // In read mode, prepare to send data to master
                            state_reg <= STATE_READ_1;
                            shift_reg <= data_in;
                        end
                    end else begin
                        state_reg <= STATE_ADDR_ACK;
                    end
                end
                STATE_WRITE_1: begin
                    // Prepare to receive data byte to write
                    if (scl_negedge) begin
                        sda_o_reg <= 1'b1; // Release SDA
                        state_reg <= STATE_WRITE_2;
                    end else begin
                        state_reg <= STATE_WRITE_1;
                    end
                end
                STATE_WRITE_2: begin
                    // Receive data byte to write
                    sda_o_reg <= 1'b1;
                    if (scl_posedge) begin
                        // Shift in data bits
                        shift_reg <= {shift_reg[6:0], sda_i_reg};
                        if (bit_count_reg > 0) begin
                            bit_count_reg <= bit_count_reg-1;
                            state_reg <= STATE_WRITE_2;
                        end else begin
                            // Store received data and toggle valid
                            data_out <= {shift_reg[6:0], sda_i_reg}; 
                            data_valid_toggle<=~data_valid_toggle;
                            state_reg <= STATE_ADDR_ACK;
                        end
                    end else begin
                        state_reg <= STATE_WRITE_2;
                    end
                end
                STATE_READ_1: begin
                    // Send data byte to master (shift out bits)
                    if (scl_negedge) begin
                        // Shift out data bits on SDA
                        {sda_o_reg, shift_reg} = {shift_reg, sda_i_reg};
                        if (bit_count_reg > 0) begin
                            bit_count_reg <= bit_count_reg-1;
                            state_reg <= STATE_READ_1;
                        end else begin
                            state_reg <= STATE_READ_2;
                        end
                    end else begin
                        state_reg <= STATE_READ_1;
                    end
                end
                STATE_READ_2: begin
                    // Read ACK bit from master after sending data
                    if (scl_negedge) begin
                        // Release SDA to allow master to drive ACK
                        sda_o_reg <= 1'b1;
                    end else begin
                        state_reg <= STATE_READ_2;
                    end
                end
            endcase
        end
    end
end

// Input filtering for SCL and SDA lines (debounce/glitch filter)
always @ (posedge clk or posedge rst) begin
    if (rst) begin
        scl_i_filter_reg <= {FILTER_LEN{1'b1}};
        sda_i_filter_reg <= {FILTER_LEN{1'b1}};
        scl_i_reg <= 1'b1;
        sda_i_reg <= 1'b1;
        last_scl_i_reg <= 1'b1;
        last_sda_i_reg <= 1'b1;
    end
    else begin
        // Shift in new SCL/SDA values for filtering
        scl_i_filter_reg <= (scl_i_filter_reg << 1) | scl_i;
        sda_i_filter_reg <= (sda_i_filter_reg << 1) | sda_i;

        // Update filtered SCL value
        if (scl_i_filter_reg == {FILTER_LEN{1'b1}}) begin
            scl_i_reg <= 1'b1;
        end else if (scl_i_filter_reg == {FILTER_LEN{1'b0}}) begin
            scl_i_reg <= 1'b0;
        end

        // Update filtered SDA value
        if (sda_i_filter_reg == {FILTER_LEN{1'b1}}) begin
            sda_i_reg <= 1'b1;
        end else if (sda_i_filter_reg == {FILTER_LEN{1'b0}}) begin
            sda_i_reg <= 1'b0;
        end

        // Store previous values for edge detection
        last_scl_i_reg <= scl_i_reg;
        last_sda_i_reg <= sda_i_reg;
    end
end

endmodule
