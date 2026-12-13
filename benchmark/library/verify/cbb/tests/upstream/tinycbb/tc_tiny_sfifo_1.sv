`timescale 1ns/100ps

`include "sim_glb.sv"

module tc;

localparam          CLK_PRD                 = 5;
localparam          DEPTH                   = 8;
localparam          DATA_BW                 = 8;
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

wire                [DATA_BW-1:0]           fifo_wdata;
wire                [DATA_BW-1:0]           fifo_rdata;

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
    rgrs = new("tc_tiny_sfifo_1", 2);

    rgrs.wait_chks_done(100_000_000);
end

initial begin:GEN_WEN
    integer             tx_num;
    integer             rnd;

    wen = 1'b0;

    cfg_fifo_afull_th  = DEPTH-2;  // afull_th<fifo_cnt<=DEPTH is afull
    cfg_fifo_aempty_th = 2; // 0<=fifo_cnt<=aempty_th   is aempty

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
assign fifo_wdata = gen_wdata;

tiny_sfifo #(
        .DEPTH                          (DEPTH                          ),	// must DEPTH>=3 if OUT_REG_EN==1'b1, else DEPTH>=2
        .DATA_BW                        (DATA_BW                        ),
//        .OUT_REG_EN                     (1'b1                           ) 	// read data is REG
        .OUT_REG_EN                     (1'b0                           ) 	// read data is combinatioanl logic
) u_tiny_sfifo ( 
        .rst_n                          (rst_n                          ),
        .clk                            (clk                            ),

        .fifo_wen                       (fifo_wen                       ),
        .fifo_wdata                     (fifo_wdata                     ),
        .fifo_full                      (fifo_full                      ),
        .fifo_afull                     (fifo_afull                     ),

        .fifo_ren                       (fifo_ren                       ),
        .fifo_empty                     (fifo_empty                     ),
        .fifo_aempty                    (fifo_aempty                    ),
        .fifo_rdata                     (fifo_rdata                     ),

        .fifo_cnt                       (fifo_cnt                       ),
        .prefetch_cnt                   (                               ),	// number of data cached in out REG, not used when OUT_REG_EN

        .cfg_fifo_afull_th              (cfg_fifo_afull_th              ),	// afull_th<fifo_cnt<
        .cfg_fifo_aempty_th             (cfg_fifo_aempty_th             ),	// 0<
        .err_fifo_ilf                   (err_fifo_ilf                   ),	// fifo internal logic fault
        .err_fifo_wof                   (err_fifo_wof                   ),	// fifo write overflow
        .err_fifo_ruf                   (err_fifo_ruf                   )	// fifo read underflow
);

always@(posedge clk or negedge rst_n) begin
    if (rst_n==1'b0) begin
        chk_rdata <=`U_DLY 0;
        err_flag  <=`U_DLY 1'b0;
    end else begin
        if (fifo_ren==1'b1) begin
            chk_rdata <=`U_DLY fifo_rdata + 1'd1;

            if (chk_rdata!=fifo_rdata) begin
                $error("chk_rdata %h is not same to fifo_rdata %h", chk_rdata, fifo_rdata);
                err_flag <=`U_DLY 1'b1;
            end
        end
    end
end
endmodule

