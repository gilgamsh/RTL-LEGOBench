module cbb_rs #(
    parameter RS_MODE = 0 //0:bypass 1:forward 2:backward 3:full
    ,         PLD_W   = 8
)(
     input wire             clk
   , input wire             rst_n
   , input wire             vld_s
   ,output wire             rdy_s
   , input wire [PLD_W-1:0] pld_s
   ,output wire             vld_m
   , input wire             rdy_m
   ,output wire [PLD_W-1:0] pld_m
);

//localparam defien
localparam RS_BYPASS   = 0; 
localparam RS_FORWARD  = 1; //slave vld+pld -> reg -> master vld+pld 
localparam RS_BACKWARD = 2; //master rdy -> reg -> slave rdy
localparam RS_FULL     = 3; //slave -> FORWARD -> BACKWARD -> master

//main code
generate
    if(RS_MODE == RS_BYPASS)begin:G_RS_BYPASS
        assign vld_m = vld_s;
        assign pld_m = pld_s;
        assign rdy_s = rdy_m;
    end //END_G_RS_BYPASS
    else if(RS_MODE == RS_FORWARD)begin:G_RS_FORWARD
        reg             rs_vld_m;
        reg [PLD_W-1:0] rs_pld_m;
        wire            hdsk_s  ;
        wire            vld_m_en;
        assign vld_m    = rs_vld_m;
        assign pld_m    = rs_pld_m;
        assign vld_m_en = vld_s || rdy_m;
        assign hdsk_s   = vld_s && rdy_s;
        assign rdy_s    = rdy_m || (~vld_m);
        always @(posedge clk or negedge rst_n)begin
            if(!rst_n)
                rs_vld_m <= 1'b0;
            else if(vld_m_en) 
                rs_vld_m <= vld_s;
        end
        always @(posedge clk)begin
            if(hdsk_s)
                rs_pld_m <= pld_s;
        end
    end //END_G_RS_FORWARD
    else if(RS_MODE == RS_BACKWARD)begin:G_RS_BACKWARD
        reg              pld_reg_vld    ;
        wire             pld_reg_vld_clr;
        wire             pld_reg_vld_set;
        wire             pld_reg_vld_en ;
        wire             nxt_pld_reg_vld;
        reg  [PLD_W-1:0] pld_reg        ;
        assign pld_reg_vld_clr = pld_reg_vld && rdy_m;  
        assign pld_reg_vld_set = vld_s && rdy_s && (~rdy_m);
        assign pld_reg_vld_en  = pld_reg_vld_set || pld_reg_vld_clr;
        assign nxt_pld_reg_vld = pld_reg_vld_set ? 1'b1 : pld_reg_vld_clr ? 1'b0 : pld_reg_vld;
        assign vld_m           = vld_s || pld_reg_vld;
        assign pld_m           = pld_reg_vld ? pld_reg : pld_s;
        assign rdy_s           = ~pld_reg_vld;
        always @(posedge clk or negedge rst_n)begin
            if(!rst_n)
                pld_reg_vld <= 1'b0;
            else if(pld_reg_vld_en) 
                pld_reg_vld <= nxt_pld_reg_vld;
        end
        always @(posedge clk)begin
            if(pld_reg_vld_set)
                pld_reg <= pld_s;
        end
    end //END_G_RS_FORWARD
    else if(RS_MODE == RS_FULL)begin:G_RS_FULL
        //forward signal define
        wire             vld_s0          ;
        wire             rdy_s0          ;
        reg  [PLD_W-1:0] pld_reg0        ;
        reg              vld_m0          ;
        wire             rdy_m0          ;
        wire             hdsk_s          ;
        wire             vld_m0_en       ;
        //backward signal define
        wire             vld_s1          ;
        wire             rdy_s1          ;
        wire             vld_m1          ;
        wire             rdy_m1          ;
        reg  [PLD_W-1:0] pld_reg1        ;
        reg              pld_reg1_vld    ;
        wire             pld_reg1_vld_clr;
        wire             pld_reg1_vld_set;
        wire             pld_reg1_vld_en ;
        wire             nxt_pld_reg1_vld;
        //forward logic
        assign rdy_s     = rdy_s0;
        assign vld_s0    = vld_s;
        assign rdy_m0    = rdy_s1;
        assign vld_m0_en = vld_s0 || rdy_m0;
        assign hdsk_s    = vld_s0 && rdy_s0;
        assign rdy_s0    = rdy_m0 || (~vld_m0);
        always @(posedge clk or negedge rst_n)begin
            if(!rst_n)
                vld_m0 <= 1'b0;
            else if(vld_m0_en) 
                vld_m0 <= vld_s;
        end
        always @(posedge clk)begin
            if(hdsk_s)
                pld_reg0 <= pld_s;
        end
        //backward logic
        assign vld_s1 = vld_m0;
        assign rdy_m1 = rdy_m;
        assign vld_m  = vld_m1;
        assign vld_m1 = vld_s1 || pld_reg1_vld;
        assign pld_m  = pld_reg1_vld ? pld_reg1 : pld_reg0;
        assign rdy_s1 = ~pld_reg1_vld;
        assign pld_reg1_vld_clr = pld_reg1_vld && rdy_m1;  
        assign pld_reg1_vld_set = vld_s1 && rdy_s1 && (~rdy_m1);
        assign pld_reg1_vld_en  = pld_reg1_vld_set || pld_reg1_vld_clr;
        assign nxt_pld_reg1_vld = pld_reg1_vld_set ? 1'b1 : pld_reg1_vld_clr ? 1'b0 : pld_reg1_vld;
        always @(posedge clk or negedge rst_n)begin
            if(!rst_n)
                pld_reg1_vld <= 1'b0;
            else if(pld_reg1_vld_en) 
                pld_reg1_vld <= nxt_pld_reg1_vld;
        end
        always @(posedge clk)begin
            if(pld_reg1_vld_set)
                pld_reg1 <= pld_reg0;
        end
    end //END_G_RS_FULL
endgenerate

endmodule