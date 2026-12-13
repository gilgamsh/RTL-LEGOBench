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

// out_cscd = in_coe*(in_dat + in_dat_2) + in_cscd;
module mul_add_cscd_wrap #(
parameter           CDW                     = 16,       // CDW<=19
parameter           IDW                     = 12,       // IDW<=18
parameter           VLD_USE                 = 1'b1,
parameter           PRE_ADD_EN              = 1'b1,
parameter           IN_REG_EN               = 1'b1,
parameter           P_REG_EN                = 1'b1,
parameter           CSCD_REG_EN             = 1'b1,
parameter           CSCD_DW                 = 35,
parameter           CSCD_HEAD               = 1'b1,
parameter           CSCD_TAIL               = 1'b1
)(
input                                       rst_n,
input                                       clk,

input                                       in_vld,
input       signed  [CDW-1:0]               in_coe,
input       signed  [IDW-1:0]               in_dat,
input       signed  [IDW-1:0]               in_dat_2,

input       signed  [CSCD_DW-1:0]           in_cscd,
output      signed  [CSCD_DW-1:0]           out_cscd
);

//################################################################################
// define local varialbe and localparam
//################################################################################
wire                                        vld_pp;

//################################################################################
// main
//################################################################################

generate if (VLD_USE==1'b1) begin:G_VLD_DLY
    wire                                        vld_ip;

    pipe_wrap #(.DW(1), .REG_EN(IN_REG_EN), .INI(1'b0)) u_vld_ip (.rst_n(rst_n), .clk(clk), .cke(1'b1), .id(in_vld), .od(vld_ip));
    pipe_wrap #(.DW(1), .REG_EN(P_REG_EN ), .INI(1'b0)) u_vld_pp (.rst_n(rst_n), .clk(clk), .cke(1'b1), .id(vld_ip), .od(vld_pp));

end else begin:G_NVLD
    assign vld_pp = 1'b1;
end endgenerate

`ifdef FPGA_EFX
    
wire  signed [IDW:0] pre_add;
wire  signed [18:0]  A;
wire  signed [17:0]  B;
wire  signed [47:0] CASCIN;
wire  signed [47:0] O;
wire  signed [47:0] CASCOUT;

assign pre_add = in_dat + in_dat_2;
assign A = $signed(in_coe);
assign B = (PRE_ADD_EN==1'b1) ? $signed(pre_add) : $signed(in_dat);
assign CASCIN = (CSCD_HEAD==1'b1) ? 48'b0 : $signed(in_cscd);
EFX_DSP48 #(
    .MODE                           ("NORMAL"                       ),
    .A_REG                          (IN_REG_EN                      ),
    .B_REG                          (IN_REG_EN                      ),
    .C_REG                          (0                              ),
    .P_REG                          (P_REG_EN                       ),
    .OP_REG                         (0                              ),
    .W_REG                          (CSCD_REG_EN                    ),
    .O_REG                          (0                              ),
    .SHIFTER                        (0                              ),
    .RST_SYNC                       (0                              ),
    .SIGNED                         (1                              ),
    .P_EXT                          ("ALIGN_RIGHT"                  ),
    .C_EXT                          ("ALIGN_RIGHT"                  ),
    .M_SEL                          ("P"                            ), // "P","C","ABC"
    .N_SEL                          (CSCD_HEAD==1'b1 ? "CONST0" : "CASCIN"), // "CONST0", "CONST1", "C", "P", "CASCIN", "CASCIN_ASR18", "CASCIN_LSR18", "W","O"
    .W_SEL                          ("X"                            ), // "P","X"
    .CASCOUT_SEL                    ("W"                            ), // "C", "P","W", "ABC"
    .CLK_POLARITY                   (1                              ),
    .CE_POLARITY                    (1                              ),
    .RST_POLARITY                   (0                              ),
    .SHIFT_ENA_POLARITY             (1                              ),
    .ROUNDING                       ("RNE"                          ),
    .A_REG_USE_CE                   (0                              ),
    .B_REG_USE_CE                   (0                              ),
    .C_REG_USE_CE                   (1                              ),
    .OP_REG_USE_CE                  (1                              ),
    .P_REG_USE_CE                   (0                              ),
    .W_REG_USE_CE                   (VLD_USE                        ),
    .O_REG_USE_CE                   (0                              ),
    .A_REG_USE_RST                  (1                              ),
    .B_REG_USE_RST                  (1                              ),
    .C_REG_USE_RST                  (1                              ),
    .OP_REG_USE_RST                 (1                              ),
    .P_REG_USE_RST                  (1                              ),
    .W_REG_USE_RST                  (1                              ),
    .O_REG_USE_RST                  (1                              )
) u_dsp48 (
    .A                              (A                              ),
    .B                              (B                              ),
    .C                              (18'b0                          ),
    .CASCIN                         (CASCIN                         ),
    .OP                             (2'b0                           ),
    .SHIFT_ENA                      (1'b0                           ), 
    .CLK                            (clk                            ), 
    .CE                             (vld_pp                         ), 
    .RST                            (rst_n                          ),
    .O                              (O                              ),
    .CASCOUT                        (CASCOUT                        ),
    .OVFL                           (                               )
);
assign out_cscd = (CSCD_TAIL==1'b1) ? O[0+:CSCD_DW] : CASCOUT[0+:CSCD_DW];

`else

localparam          SEL_DW                  = (PRE_ADD_EN==1'b1) ? IDW+1 : IDW;
localparam          PRDCT_DW                = SEL_DW+CDW;

wire        signed  [SEL_DW-1:0]            in_sel;
wire        signed  [SEL_DW-1:0]            dat_p;
wire        signed  [PRDCT_DW-1:0]          prdct;
wire        signed  [PRDCT_DW-1:0]          prdct_p;
wire        signed  [CSCD_DW-1:0]           sum;

assign in_sel = (PRE_ADD_EN==1'b1) ? in_dat + in_dat_2 : in_dat;
pipe_wrap #(.DW(SEL_DW), .REG_EN(IN_REG_EN)) u_dat (.rst_n(rst_n), .clk(clk), .cke(1'b1), .id(in_sel), .od(dat_p));

assign prdct = in_coe*dat_p;
pipe_wrap #(.DW(PRDCT_DW), .REG_EN(P_REG_EN)) u_prdct (.rst_n(rst_n), .clk(clk), .cke(1'b1), .id(prdct), .od(prdct_p));

assign sum = (CSCD_HEAD==1'b1) ? prdct_p : prdct_p + in_cscd;
pipe_wrap #(.DW(CSCD_DW), .REG_EN(CSCD_REG_EN)) u_cscd (.rst_n(rst_n), .clk(clk), .cke(vld_pp), .id(sum), .od(out_cscd));

`endif

//################################################################################
// ASSERTION
//################################################################################

`ifdef CBB_ASSERT_ON
// synopsys translate_off


// synopsys translate_on
`endif

endmodule
