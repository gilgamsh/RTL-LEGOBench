module jpeg_runlength_stage1 (
    input  logic clk_in,
    input  logic reset_in,
    input  logic enable_in,
    input  logic go_in,
    input  logic signed [11:0] din_in,
    output logic [3:0] rlen_out,
    output logic [3:0] size_out,
    output logic signed [11:0] amp_out,
    output logic den_out,
    output logic dcterm_out
);
    logic [5:0] block_pos;
    logic [3:0] zero_run;

    function automatic [3:0] coefficient_size(
        input logic signed [11:0] value
    );
        integer signed signed_value;
        integer unsigned magnitude;
        integer bits;
        begin
            signed_value = {{20{value[11]}}, value};
            magnitude = signed_value < 0 ? -signed_value : signed_value;
            bits = 0;
            while (magnitude != 0) begin
                bits = bits + 1;
                magnitude = magnitude >> 1;
            end
            coefficient_size = bits[3:0];
        end
    endfunction

    always_ff @(posedge clk_in) begin
        if (reset_in) begin
            block_pos <= 6'd0;
            zero_run <= 4'd0;
            rlen_out <= 4'd0;
            size_out <= 4'd0;
            amp_out <= 12'sd0;
            den_out <= 1'b0;
            dcterm_out <= 1'b0;
        end else if (enable_in) begin
            rlen_out <= 4'd0;
            size_out <= 4'd0;
            amp_out <= 12'sd0;
            den_out <= 1'b0;
            dcterm_out <= 1'b0;

            if (go_in) begin
                block_pos <= 6'd0;
                zero_run <= 4'd0;
                size_out <= coefficient_size(din_in);
                amp_out <= din_in;
                den_out <= 1'b1;
                dcterm_out <= 1'b1;
            end else begin
                if (block_pos != 6'd63)
                    block_pos <= block_pos + 6'd1;

                if (din_in == 0) begin
                    if (zero_run == 4'd15) begin
                        // Sixteen zeros are represented by one JPEG ZRL symbol.
                        rlen_out <= 4'd15;
                        zero_run <= 4'd0;
                        den_out <= 1'b1;
                    end else if (block_pos == 6'd62) begin
                        // A partial trailing run is replaced by EOB.
                        zero_run <= 4'd0;
                        den_out <= 1'b1;
                    end else begin
                        zero_run <= zero_run + 4'd1;
                    end
                end else begin
                    rlen_out <= zero_run;
                    size_out <= coefficient_size(din_in);
                    amp_out <= din_in;
                    zero_run <= 4'd0;
                    den_out <= 1'b1;
                end
            end
        end
    end
endmodule
