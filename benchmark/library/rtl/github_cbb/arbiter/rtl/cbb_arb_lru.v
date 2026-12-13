module cbb_arb_lru #(
    parameter REQ_NUM = 4
)(
    input wire               clk
  , input wire               rst_n
  , input wire               upd   //update grant result
  , input wire [REQ_NUM-1:0] req
  ,output wire [REQ_NUM-1:0] grt
);

//signal define
genvar i, j; //row, col
wire [REQ_NUM-1:0] matrix_pre [REQ_NUM-1:0];
wire [REQ_NUM-1:0] matrix_en  [REQ_NUM-2:0];
reg  [REQ_NUM-1:0] matrix     [REQ_NUM-2:0];

//main code
generate 
    for(i=0;i<REQ_NUM;i=i+1)begin:G_MATRIX_PRE_ROW
        for(j=0;j<REQ_NUM;j=j+1)begin:G_MATRIX_PRE_COL
            if(i==j)begin:G_MATRIX_PRE_PART0
                assign matrix_pre[i][j] = 1'b0;
            end //END_G_MATRIX_PRE_PART0
            else if(i<j)begin:G_MATRIX_PRE_PART1
                assign matrix_pre[i][j] = matrix[i][j];
            end //END_G_MATRIX_PRE_PART0
            else begin:G_MATRIX_PRE_PART2
                assign matrix_pre[i][j] = ~matrix[j][i];
            end //END_G_MATRIX_PRE_PART2
        end //END_G_MATRIX_PRE_COL
    end //END_G_MATRIX_PRE_ROW
endgenerate

generate 
    for(i=0;i<REQ_NUM-1;i=i+1)begin:G_MATRIX_ROW
        for(j=i+1;j<REQ_NUM;j=j+1)begin:G_MATRIX_COL
            assign matrix_en[i][j] = upd & (grt[i] | grt[j]);
            always @(posedge clk or negedge rst_n)begin
                if(!rst_n)
                    matrix[i][j] <= 1'b0;
                else if(matrix_en[i][j])
                    matrix[i][j] <= grt[i]; 
            end       
        end //END_G_MATRIX_COL
    end //END_G_MATRIX_ROW
endgenerate

generate 
    for(i=0;i<REQ_NUM;i=i+1)begin:G_GRT
        assign grt[i] = req[i] & ~(|(req & matrix_pre[i])); 
    end //END_G_GRT
endgenerate

endmodule