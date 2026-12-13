//################################################################################
// MIT License
// Copyright (c) 2024 ZhangYihua
//
// Change Logs:
// Date           Author       Notes
// 2020-06-24     ZhangYihua   first version
//
// Description  : 
//################################################################################

module bid_rw_reg #(
parameter           DW                      = 1,
parameter           INI                     = {DW{1'b0}}
) ( 
input                                       rst_cfg_n,
input                                       clk,

input                                       cs,
input                                       re,
input                                       we,
input               [DW-1:0]                wd,

input                                       bwe,    // backward(hardware to software) write enable
input               [DW-1:0]                bwd,    // backward(hardware to software) write data
output  reg         [DW-1:0]                q,
output                                      fwe,    // forward(software to hardware) write enable
output                                      fre     // forward(software to hardware) read enable
);

//################################################################################
// define local varialbe and localparam
//################################################################################

//################################################################################
// main
//################################################################################

always@(posedge clk or negedge rst_cfg_n) begin
    if (rst_cfg_n==1'b0) begin
        q <=`U_DLY INI;
    end else begin
        if ((cs==1'b1) && (we==1'b1))
            q <=`U_DLY wd;
        else if (bwe==1'b1)
            q <=`U_DLY bwd;
        else
            ;
    end
end

assign fwe = cs & we;
assign fre = cs & re;

//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off


// synopsys translate_on
`endif

endmodule
