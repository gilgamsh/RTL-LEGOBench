//################################################################################
// MIT License
// Copyright (c) 2024 ZhangYihua
//
// Change Logs:
// Date           Author       Notes
// 2020-06-09     ZhangYihua   first version
//
// Description  : a special DFF which could transfer from metastable state to stable 1 or 0 
//                with higher probability during a specified period
//################################################################################

module meta_dff_wrap #(
parameter   [0:0]   INI                     = 1'b0
) ( 
input                                       rst_n,
input                                       clk,

input                                       d,
output                                      q
);

//################################################################################
// define local varialbe and localparam
//################################################################################


//################################################################################
// main
//################################################################################

`ifdef FPGA     // generally, thers is no such DFF in FPGA device
    reg     q_meta /* synthesis syn_preserve = 1 */ ;

    always@(posedge clk or negedge rst_n) begin
        if (rst_n==1'b0) begin
            q_meta <=`U_DLY INI;
        end else begin
            q_meta <=`U_DLY d;
        end
    end
    assign q = q_meta;
//`elsif XXXXX
//    syncell u_syncell();
`elsif META_CELL_SIM
    reg     q_meta;

    always@(posedge clk or negedge rst_n) begin
        if (rst_n==1'b0) begin
            q_meta <=`U_DLY INI;
        end else begin
            q_meta <=`U_DLY d;
        end
    end
    assign q = q_meta;
`else
    `ifdef PARAMETER_NULL_CHECK  
    vendor_null u_vendor_null();
    `endif
`endif


//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off


// synopsys translate_on
`endif

endmodule
