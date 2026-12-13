//################################################################################
// MIT License
// Copyright (c) 2024 ZhangYihua
//
// Change Logs:
// Date           Author       Notes
// 2020-10-15     ZhangYihua   first version
//
// Description  : Exponential Moving Average
//                avg_data = (1-1/2^k)*avg_data + (1/2^k)*cur_data
//                         = avg_data + (1/2^k)*(cur_dat - avg_data)
//################################################################################

module s_ema #(     // signed Exponential Moving Average, range [-2^(DW-1):2^(DW-1)-1]
parameter           DW                      = 16,   // data width
parameter           K_MAX                   = 14,   // Maximum of cfg_k, K_MAX>=1
parameter           K_MIN                   =  5,   // Minimum of cfg_k

// the following parameters are calculated automatically
parameter           KW                      = $clog2(K_MAX+1)  // range [K_MIN:K_MAX]
) ( 
input                                       rst_n,
input                                       clk,
input                                       cke,

input                                       cur_vld,
input       signed  [DW-1:0]                cur_data,
output      signed  [DW-1:0]                avg_data,

input                                       cfg_clr,
input       signed  [DW-1:0]                cfg_ini,
input               [KW-1:0]                cfg_k       // range [K_MIN:K_MAX], alpha = 1/2^k
);

//################################################################################
// define local varialbe and localparam
//################################################################################
localparam          ACC_BW                  = DW+K_MAX;

wire        signed  [DW+1-1:0]              diff;
wire        signed  [ACC_BW-1:0]            acc_c;
reg         signed  [ACC_BW-1:0]            acc;
wire        signed  [ACC_BW-1:0]            cfg_ini_e;
wire        signed  [ACC_BW-1:0]            cfg_ini_s;

//################################################################################
// main
//################################################################################

//                avg_data = (1-1/2^k)*avg_data + (1/2^k)*cur_data
//                         = avg_data + (1/2^k)*(cur_dat - avg_data)
assign diff = cur_data - avg_data;

assign acc_c = acc + diff;      // it's true that -2^(DW+K_MAX-1) <= (acc + diff) < 2^(DW+K_MAX-1)
always@(posedge clk or negedge rst_n) begin
    if (rst_n==1'b0) begin
        acc <=`U_DLY {ACC_BW{1'b0}};
    end else if (cke==1'b1) begin
        if (cfg_clr==1'b1) begin
            acc <=`U_DLY cfg_ini_s;
        end else if (cur_vld==1'b1) begin
            acc <=`U_DLY acc_c;
        end else
            ;
    end else
        ;
end

assign avg_data = (cfg_k>$unsigned(K_MAX)) ? (acc>>>K_MAX) :
                  (cfg_k<$unsigned(K_MIN)) ? (acc>>>K_MIN) :
                                             (acc>>>cfg_k);

assign cfg_ini_e = cfg_ini;
assign cfg_ini_s = (cfg_k>$unsigned(K_MAX)) ? (cfg_ini_e<<<K_MAX) :
                   (cfg_k<$unsigned(K_MIN)) ? (cfg_ini_e<<<K_MIN) :
                                              (cfg_ini_e<<<cfg_k);

//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off


// synopsys translate_on
`endif

endmodule
