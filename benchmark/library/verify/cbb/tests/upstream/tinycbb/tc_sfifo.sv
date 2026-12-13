`timescale 1ns/100ps

`include "sim_glb.sv"

module tc;

localparam          CLK_PRD                 = 5;
localparam          DEPTH                   = 16;
localparam          DATA_BW                 = 8;
localparam          RDPL_NUM                = 2;        // Read Data Pipe Line number
localparam          ADDR_BW                 = $clog2(DEPTH);    // address range [0:DEPTH-1]
localparam          CNT_BW                  = $clog2(DEPTH + 1);// counter range [0:DEPTH]

reg                                         rst_n;
reg                                         clk;

reg                                         wen;
reg                                         ren;

wire                                        fifo_wen;
wire                                        fifo_full;
wire                                        fifo_afull;

wire                                        fifo_ren;
wire                                        fifo_empty;
wire                                        fifo_aempty;

wire                [CNT_BW-1:0]            fifo_cnt;

reg                 [ADDR_BW-1:0]           cfg_fifo_afull_th;  // afull_th<fifo_cnt<=DEPTH is afull
reg                 [ADDR_BW-1:0]           cfg_fifo_aempty_th; // 0<=fifo_cnt<=aempty_th   is aempty
wire                                        err_fifo_ilf;       // fifo internal logic fault
wire                                        err_fifo_wof;       // fifo write overflow
wire                                        err_fifo_ruf;       // fifo read underflow

wire                                        mem_wen;
wire                [ADDR_BW-1:0]           mem_waddr;
wire                [DATA_BW-1:0]           mem_wdata;

wire                                        mem_ren;
wire                [RDPL_NUM-1:0]          mem_rdpl_ce;
wire                [ADDR_BW-1:0]           mem_raddr;
wire                                        mem_rvld;
wire                [DATA_BW-1:0]           mem_rdata;

reg                 [DATA_BW-1:0]           gen_wdata;
reg                 [DATA_BW-1:0]           chk_rdata;
reg                                         err_flag;

initial begin:CRG
    rst_n=1'b0;
    clk=1'b0;

    fork
        rst_n=#100.5 1'b1;
        forever clk=#CLK_PRD ~clk;
    join
end

RGRS_MNG    rgrs;
initial begin:REGRESS
    rgrs = new("tc_sfifo", 2);

    rgrs.wait_chks_done(100_000_000);
end

initial begin:GEN_WEN
    integer             tx_num;
    integer             rnd;

    wen = 1'b0;
    cfg_fifo_afull_th  = DEPTH - 4;  // afull_th<fifo_cnt<=DEPTH is afull
    cfg_fifo_aempty_th = 4; // 0<=fifo_cnt<=aempty_th   is aempty

    @(posedge rst_n);

    tx_num=0;
    @(posedge clk);
    while(tx_num<100_000) begin
        rnd = $urandom_range(1,100);

        if (rnd<=80) begin
            wen = `U_DLY 1'b1;
            @(posedge clk);
            while(fifo_full==1'b1) begin
                @(posedge clk);
            end

            tx_num = tx_num + 1;
        end
        else begin
            wen = `U_DLY 1'b0;
            @(posedge clk);
        end
    end
    wen = `U_DLY 1'b0;

    rgrs.one_chk_done("wen num is done.");
end

initial begin:GEN_REN
    integer             rx_num;
    integer             rnd;

    ren = 1'b0;

    @(posedge rst_n);

    rx_num=0;
    @(posedge clk);
    while(rx_num<100_000) begin
        rnd = $urandom_range(1,100);

        if (rnd<=85) begin
            ren = `U_DLY 1'b1;
            @(posedge clk);
            while(fifo_empty==1'b1) begin
                @(posedge clk);
            end

            rx_num = rx_num + 1;
        end
        else begin
            ren = `U_DLY 1'b0;
            @(posedge clk);
        end
    end
    ren = `U_DLY 1'b0;

    rgrs.one_chk_done("ren num is done.");
end
assign fifo_wen = wen & (~fifo_full);
assign fifo_ren = ren & (~fifo_empty);

always@(posedge clk or negedge rst_n) begin
    if (rst_n==1'b0) begin
        gen_wdata <=`U_DLY 0;
    end else begin
        if (fifo_wen==1'b1) begin
            gen_wdata <=`U_DLY gen_wdata + 1'd1;
        end
    end
end
assign mem_wdata = gen_wdata;

sfifo_ctrl #(
        .DEPTH                          (DEPTH                          ) 	// must DEPTH>=2
) u_sfifo ( 
        .rst_n                          (rst_n                          ),
        .clk                            (clk                            ),

        .fifo_wen                       (fifo_wen                       ),
        .fifo_full                      (fifo_full                      ),
        .fifo_afull                     (fifo_afull                     ),

        .fifo_ren                       (fifo_ren                       ),
        .fifo_empty                     (fifo_empty                     ),
        .fifo_aempty                    (fifo_aempty                    ),

        .fifo_cnt                       (fifo_cnt                       ),

        .mem_wen                        (mem_wen                        ),
        .mem_waddr                      (mem_waddr                      ),
        .mem_ren                        (mem_ren                        ),
        .mem_raddr                      (mem_raddr                      ),

        .cfg_fifo_afull_th              (cfg_fifo_afull_th              ),	// afull_th<fifo_cnt<
        .cfg_fifo_aempty_th             (cfg_fifo_aempty_th             ),	// 0<
        .err_fifo_ilf                   (err_fifo_ilf                   ),	// fifo internal logic fault
        .err_fifo_wof                   (err_fifo_wof                   ),	// fifo write overflow
        .err_fifo_ruf                   (err_fifo_ruf                   )	// fifo read underflow
);

tpram_wrap #(
        .DEPTH                          (DEPTH                          ),
        .DATA_BW                        (DATA_BW                        ),
        .RDPL_NUM                       (RDPL_NUM                       ),	// Read Data Pipe Line number
        .USER_DEF_TAG                   ("NONE"                         ),
        .ECC_MODE                       ("NONE"                         ) 	// Single Error Correction only, not support Double Error Detection
) u_mem ( 
        .rst_wr_n                       (rst_n                          ),
        .clk_wr                         (clk                            ),
        .mem_wen                        (mem_wen                        ),
        .mem_waddr                      (mem_waddr                      ),
        .mem_wdata                      (mem_wdata                      ),
        .cfg_frc_sbe                    (1'b0                           ),	// support at ECC_MODE

        .rst_rd_n                       (rst_n                          ),
        .clk_rd                         (clk                            ),
        .mem_ren                        (mem_ren                        ),
        .mem_rdpl_ce                    (mem_rdpl_ce                    ),
        .mem_raddr                      (mem_raddr                      ),
        .mem_rvld                       (mem_rvld                       ),
        .mem_rdata                      (mem_rdata                      ),
        .alm_ecc_err                    (                               ),	// support at ECC_MODE
        .alm_ecc_dbe                    (                               )	// support at ECC_MODE
);
assign mem_rdpl_ce = {RDPL_NUM{1'b1}};

always@(posedge clk or negedge rst_n) begin
    if (rst_n==1'b0) begin
        chk_rdata <=`U_DLY 0;
        err_flag  <=`U_DLY 1'b0;
    end else begin
        if (mem_rvld==1'b1) begin
            chk_rdata <=`U_DLY mem_rdata + 1'd1;

            if (chk_rdata!=mem_rdata) begin
                $error("chk_rdata %h is not same to mem_rdata %h", chk_rdata, mem_rdata);
                err_flag <=`U_DLY 1'b1;
            end
        end
    end
end
endmodule

