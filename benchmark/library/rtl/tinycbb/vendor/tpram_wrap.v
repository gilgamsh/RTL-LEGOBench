//################################################################################
// MIT License
// Copyright (c) 2024 ZhangYihua
//
// Change Logs:
// Date           Author       Notes
// 2020-05-18     ZhangYihua   first version
//
// Description  : 
//################################################################################

// two-port RAM
module tpram_wrap #(
parameter           DEPTH                   = 512,
parameter           DATA_BW                 = 18,
parameter           RDPL_NUM                = 2,        // Read Data Pipe Line number
parameter           USER_DEF_TAG            = "NONE",
parameter           ECC_MODE                = "NONE",       // no ECC
//parameter           ECC_MODE                = "SEC_ONLY",   // Single Error Correction only, not support Double Error Detection
//parameter           ECC_MODE                = "SEC_DED",    // Single Error-bit Correction and Double Error-bit Detecttion

// the following parameters are calculated automatically
parameter           ADDR_BW                 = $clog2(DEPTH)
) ( 
input                                       rst_wr_n,
input                                       clk_wr,
input                                       mem_wen,
input               [ADDR_BW-1:0]           mem_waddr,
input               [DATA_BW-1:0]           mem_wdata,

input                                       cfg_frc_sbe,    // support at ECC_MODE=="SEC_ONLY" or "SEC_DED"

input                                       rst_rd_n,
input                                       clk_rd,
input                                       mem_ren,
input               [RDPL_NUM-1:0]          mem_rdpl_ce,
input               [ADDR_BW-1:0]           mem_raddr,
output                                      mem_rvld,
output              [DATA_BW-1:0]           mem_rdata,

output                                      alm_ecc_err,    // support at ECC_MODE=="SEC_ONLY" or "SEC_DED"
output                                      alm_ecc_dbe     // support at ECC_MODE=="SEC_DED"
);

//################################################################################
// define local varialbe and localparam
//################################################################################
localparam          ECC_BW                  = ecc_cw_f(DATA_BW, ECC_MODE);

wire                [ECC_BW+DATA_BW-1:0]    d_enc;
wire                [ECC_BW+DATA_BW-1:0]    d_mem;

//################################################################################
// main
//################################################################################

generate if (ECC_MODE=="SEC_ONLY") begin:G_SEC_ONLY
    reg                                         frc_sbe_req;

    always@(posedge clk_wr or negedge rst_wr_n) begin
        if (rst_wr_n==1'b0) begin
            frc_sbe_req <=`U_DLY 1'b0;
        end else begin
            if (cfg_frc_sbe==1'b1) begin
                frc_sbe_req <=`U_DLY 1'b1;
            end else if (mem_wen==1'b1) begin
                frc_sbe_req <=`U_DLY 1'b0;
            end
        end
    end

    sec_only_enc #(.DW(DATA_BW)) u_enc (.frc_sbe(frc_sbe_req), .od(mem_wdata), .cd(d_enc));
    sec_only_dec #(.DW(DATA_BW)) u_dec (.cd(d_mem), .od(mem_rdata), .s(), .err(alm_ecc_err));
    assign alm_ecc_dbe = 1'b0;  // not suppport it at "SEC_ONLY"
end else if (ECC_MODE=="SEC_DED") begin:G_SEC_DED
    reg                                         frc_sbe_req;

    always@(posedge clk_wr or negedge rst_wr_n) begin
        if (rst_wr_n==1'b0) begin
            frc_sbe_req <=`U_DLY 1'b0;
        end else begin
            if (cfg_frc_sbe==1'b1) begin
                frc_sbe_req <=`U_DLY 1'b1;
            end else if (mem_wen==1'b1) begin
                frc_sbe_req <=`U_DLY 1'b0;
            end
        end
    end

    sec_ded_enc  #(.DW(DATA_BW)) u_enc (.frc_sbe(frc_sbe_req), .frc_dbe(1'b0), .od(mem_wdata), .cd(d_enc));
    sec_ded_dec  #(.DW(DATA_BW)) u_dec (.cd(d_mem), .od(mem_rdata), .s(), .err(alm_ecc_err), .sbe(), .dbe(alm_ecc_dbe));
end else begin:G_NONE
    assign d_enc = mem_wdata;
    assign mem_rdata = d_mem;
    assign alm_ecc_err = 1'b0;  // not suppport it at "NONE"
    assign alm_ecc_dbe = 1'b0;  // not suppport it at "SEC_ONLY"
end endgenerate

`ifdef FPGA_ALTERA

reg                 [ECC_BW+DATA_BW-1:0]    mem_ary[DEPTH-1:0] /* synthesis syn_ramstyle="block_ram" */ ;
reg                 [ECC_BW+DATA_BW-1:0]    q_pl[RDPL_NUM:0];
reg                 [RDPL_NUM+1-1:0]        ren_pl;

always@(posedge clk_wr) begin
    if (mem_wen==1'b1) begin
        mem_ary[mem_waddr] <=`U_DLY d_enc;
    end
end

always@(*) begin
    q_pl[0] = mem_ary[mem_raddr];
    ren_pl[0] = mem_ren;
end

genvar g;
generate for (g=0; g<RDPL_NUM; g=g+1) begin:G_RDPL

    always@(posedge clk_rd) begin
        if (g==0) begin
            if ((mem_ren==1'b1) && (mem_rdpl_ce[g]==1'b1)) begin
                q_pl[g+1] <=`U_DLY q_pl[g];
            end
        end else begin
            if (mem_rdpl_ce[g]==1'b1) begin
                q_pl[g+1] <=`U_DLY q_pl[g];
            end
        end
    end
    
    always@(posedge clk_rd or negedge rst_rd_n) begin
        if (rst_rd_n==1'b0) begin
            ren_pl[g+1] <=`U_DLY 1'b0;
        end else begin
            if (mem_rdpl_ce[g]==1'b1) begin
                ren_pl[g+1] <=`U_DLY ren_pl[g];
            end

            if (g==RDPL_NUM-1) begin
                if (mem_rdpl_ce[g]==1'b0 && ren_pl[g+1]==1'b1) begin
                    ren_pl[g+1] <=`U_DLY 1'b0;
                end
            end
        end
    end

end endgenerate
assign d_mem = q_pl[RDPL_NUM];

assign mem_rvld = ren_pl[RDPL_NUM];

`elsif FPGA_EFX

reg                 [ECC_BW+DATA_BW-1:0]    mem_ary[DEPTH-1:0] /* synthesis syn_ramstyle="block_ram" */ ;
reg                 [ECC_BW+DATA_BW-1:0]    q_pl[RDPL_NUM:0];
reg                 [RDPL_NUM+1-1:0]        ren_pl;

always@(posedge clk_wr) begin
    if (mem_wen==1'b1) begin
        mem_ary[mem_waddr] <=`U_DLY d_enc;
    end
end

always@(*) begin
    q_pl[0] = mem_ary[mem_raddr];
    ren_pl[0] = mem_ren;
end

genvar g;
generate for (g=0; g<RDPL_NUM; g=g+1) begin:G_RDPL

    always@(posedge clk_rd) begin
        if (g==0) begin
            if ((mem_ren==1'b1) && (mem_rdpl_ce[g]==1'b1)) begin
                q_pl[g+1] <=`U_DLY q_pl[g];
            end
        end else begin
            if (mem_rdpl_ce[g]==1'b1) begin
                q_pl[g+1] <=`U_DLY q_pl[g];
            end
        end
    end
    
    always@(posedge clk_rd or negedge rst_rd_n) begin
        if (rst_rd_n==1'b0) begin
            ren_pl[g+1] <=`U_DLY 1'b0;
        end else begin
            if (mem_rdpl_ce[g]==1'b1) begin
                ren_pl[g+1] <=`U_DLY ren_pl[g];
            end

            if (g==RDPL_NUM-1) begin
                if (mem_rdpl_ce[g]==1'b0 && ren_pl[g+1]==1'b1) begin
                    ren_pl[g+1] <=`U_DLY 1'b0;
                end
            end
        end
    end

end endgenerate
assign d_mem = q_pl[RDPL_NUM];

assign mem_rvld = ren_pl[RDPL_NUM];

`elsif FPGA_XILINX

reg                 [ECC_BW+DATA_BW-1:0]    mem_ary[DEPTH-1:0] /* synthesis syn_ramstyle="no_rw_check" */ ;
reg                 [ECC_BW+DATA_BW-1:0]    q_pl[RDPL_NUM:0];
reg                 [RDPL_NUM+1-1:0]        ren_pl;

always@(posedge clk_wr) begin
    if (mem_wen==1'b1) begin
        mem_ary[mem_waddr] <=`U_DLY d_enc;
    end
end

always@(*) begin
    q_pl[0] = mem_ary[mem_raddr];
    ren_pl[0] = mem_ren;
end

genvar g;
generate for (g=0; g<RDPL_NUM; g=g+1) begin:G_RDPL

    always@(posedge clk_rd) begin
        if (g==0) begin
            if ((mem_ren==1'b1) && (mem_rdpl_ce[g]==1'b1)) begin
                q_pl[g+1] <=`U_DLY q_pl[g];
            end
        end else begin
            if (mem_rdpl_ce[g]==1'b1) begin
                q_pl[g+1] <=`U_DLY q_pl[g];
            end
        end
    end
    
    always@(posedge clk_rd or negedge rst_rd_n) begin
        if (rst_rd_n==1'b0) begin
            ren_pl[g+1] <=`U_DLY 1'b0;
        end else begin
            if (mem_rdpl_ce[g]==1'b1) begin
                ren_pl[g+1] <=`U_DLY ren_pl[g];
            end

            if (g==RDPL_NUM-1) begin
                if (mem_rdpl_ce[g]==1'b0 && ren_pl[g+1]==1'b1) begin
                    ren_pl[g+1] <=`U_DLY 1'b0;
                end
            end
        end
    end

end endgenerate
assign d_mem = q_pl[RDPL_NUM];

assign mem_rvld = ren_pl[RDPL_NUM];

//`elsif XXXXX for ASIC
    // ASIC memory
`else

    `ifdef PARAMETER_NULL_CHECK  
    vendor_null u_vendor_null();
    `endif
    
`endif

`include "func_ecc.v"   // refer to ecc_cw_f()

//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off

a_rd_wr_conflict: assert property (@(posedge clk_wr) disable iff (!rst_wr_n)
    ((mem_wen & mem_ren)==1'b0 || mem_waddr!=mem_raddr)
) else begin
    $error("read and write spram at the same time.");
    $stop;
end

a_wr_rd_conflict: assert property (@(posedge clk_rd) disable iff (!rst_rd_n)
    ((mem_wen & mem_ren)==1'b0 || mem_waddr!=mem_raddr)
) else begin
    $error("read and write spram at the same time.");
    $stop;
end

// synopsys translate_on
`endif

endmodule
