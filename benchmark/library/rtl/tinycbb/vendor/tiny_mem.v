//################################################################################
// MIT License
// Copyright (c) 2024 ZhangYihua
//
// Change Logs:
// Date           Author       Notes
// 2020-06-01     ZhangYihua   first version
//
// Description  : 
//################################################################################
 
module tiny_mem #(
parameter           DEPTH                   = 16,
parameter           DATA_BW                 = 18,
parameter           OUT_REG_EN              = 1'b1,     // read data is REG, total depth is DEPTH+1
//parameter           OUT_REG_EN              = 1'b0,   // read data is combinatioanl logic

// the following parameters are calculated automatically
parameter           ADDR_BW                 = $clog2(DEPTH)
) ( 
input                                       rst_wr_n,
input                                       clk_wr,
input                                       mem_wen,
input               [ADDR_BW-1:0]           mem_waddr,
input               [DATA_BW-1:0]           mem_wdata,

input                                       rst_rd_n,
input                                       clk_rd,
input                                       mem_ren,
input               [ADDR_BW-1:0]           mem_raddr,
output                                      mem_rvld,
output              [DATA_BW-1:0]           mem_rdata
);

//################################################################################
// define local varialbe and localparam
//################################################################################
localparam          DEPTH_EXP               = 1<<ADDR_BW;

`ifdef FPGA_ALTERA
reg                 [DATA_BW-1:0]           mem_ary[DEPTH-1:0] /* synthesis syn_ramstyle="registers" */ ;
`else
reg                 [DATA_BW-1:0]           mem_ary[DEPTH-1:0] /* synthesis syn_ramstyle="no_rw_check" */ ;
`endif

wire                [DATA_BW-1:0]           q;

//################################################################################
// main
//################################################################################

always@(posedge clk_wr) begin
    if (mem_wen==1'b1) begin
        mem_ary[mem_waddr] <=`U_DLY mem_wdata;
    end
end

generate if (DEPTH==DEPTH_EXP) begin:G_PWR2

    assign q = mem_ary[mem_raddr];

end else begin:G_NPWR2

    reg                 [DATA_BW-1:0]           mem_ary_e[DEPTH_EXP-1:0];
    
    always@(*) begin:EXPAND
        integer         i;

        for (i=0; i<DEPTH; i=i+1) begin
             mem_ary_e[i] = mem_ary[i];
        end

        for (i=DEPTH; i<DEPTH_EXP; i=i+1) begin
`ifdef ARRAY_ADDR_OUT_OF_RANGE_RD_X
             mem_ary_e[i] = {DATA_BW{1'bx}};
`else
             mem_ary_e[i] = {DATA_BW{1'b0}};
`endif
        end
    end

    assign q = mem_ary_e[mem_raddr];

end endgenerate

generate if (OUT_REG_EN==1'b1) begin:G_REG

    reg                 [DATA_BW-1:0]           q_1d;
    reg                                         ren_1d;
    
    always@(posedge clk_rd or negedge rst_rd_n) begin
        if (rst_rd_n==1'b0) begin
            q_1d <=`U_DLY {DATA_BW{1'b0}};
        end else begin
            if (mem_ren==1'b1)
                q_1d <=`U_DLY q;
            else
                ;
        end
    end

    always@(posedge clk_rd or negedge rst_rd_n) begin
        if (rst_rd_n==1'b0) begin
            ren_1d <=`U_DLY 1'b0;
        end else begin
            ren_1d <=`U_DLY mem_ren;
        end
    end

    assign mem_rdata = q_1d;
    assign mem_rvld  = ren_1d;

end else begin:G_NREG

    assign mem_rdata = q;
    assign mem_rvld  = mem_ren;

end endgenerate

//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off


// synopsys translate_on
`endif

endmodule
