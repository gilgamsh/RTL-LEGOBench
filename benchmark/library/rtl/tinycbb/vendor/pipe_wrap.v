//################################################################################
// MIT License
// Copyright (c) 2024 ZhangYihua
//
// Change Logs:
// Date           Author       Notes
// 2023-03-02     ZhangYihua   first version
//
// Description  : 
//################################################################################

module pipe_wrap #(
parameter           DW                      = 8,
parameter           REG_EN                  = 1'b1,
parameter           INI                     = {DW{1'b0}}
) (
input                                       rst_n,
input                                       clk,
input                                       cke,

input               [DW-1:0]                id,
output              [DW-1:0]                od
);
//################################################################################
// define local varialbe and localparam
//################################################################################


//################################################################################
// main
//################################################################################

generate if (REG_EN==1'b1) begin:G_REG
    reg                 [DW-1:0]                d_r;

    always@(posedge clk or negedge rst_n) begin
        if (rst_n==1'b0) begin
            d_r <=`U_DLY INI;
        end else if (cke==1'b1) begin
            d_r <=`U_DLY id;
        end
    end

    assign od = d_r;
end else begin:G_NREG
    assign od = id;
end endgenerate

//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off


// synopsys translate_on
`endif

endmodule
