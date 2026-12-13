module search_binary_search_tree #(
    parameter DATA_WIDTH = 16,
    parameter ARRAY_SIZE = 5
) (
    input  wire clk,
    input  wire reset,
    input  wire start,
    input  wire [DATA_WIDTH-1:0] search_key,
    input  wire [$clog2(ARRAY_SIZE):0] root,
    input  wire [ARRAY_SIZE*DATA_WIDTH-1:0] keys,
    input  wire [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] left_child,
    input  wire [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] right_child,
    output reg  [$clog2(ARRAY_SIZE):0] key_position,
    output reg  complete_found,
    output reg  search_invalid
);
    localparam integer PTR_WIDTH = $clog2(ARRAY_SIZE) + 1;
    localparam [DATA_WIDTH-1:0] INVALID_KEY = {DATA_WIDTH{1'b1}};
    localparam [PTR_WIDTH-1:0] INVALID_PTR = {PTR_WIDTH{1'b1}};

    reg busy;
    reg [PTR_WIDTH-1:0] current;
    integer steps;
    function automatic [PTR_WIDTH-1:0] inorder_rank(
        input [DATA_WIDTH-1:0] key,
        input [ARRAY_SIZE*DATA_WIDTH-1:0] values
    );
        integer i;
        integer count;
        begin
            count = 0;
            for (i = 0; i < ARRAY_SIZE; i = i + 1)
                if (values[i*DATA_WIDTH +: DATA_WIDTH] != INVALID_KEY &&
                    values[i*DATA_WIDTH +: DATA_WIDTH] < key)
                    count = count + 1;
            inorder_rank = count[PTR_WIDTH-1:0];
        end
    endfunction

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            busy <= 1'b0;
            current <= INVALID_PTR;
            steps <= 0;
            key_position <= INVALID_PTR;
            complete_found <= 1'b0;
            search_invalid <= 1'b0;
        end else begin
            complete_found <= 1'b0;
            search_invalid <= 1'b0;
            if (!busy) begin
                if (start) begin
                    key_position <= INVALID_PTR;
                    steps <= 0;
                    if (root == INVALID_PTR || root >= ARRAY_SIZE ||
                        keys[root*DATA_WIDTH +: DATA_WIDTH] == INVALID_KEY) begin
                        search_invalid <= 1'b1;
                    end else begin
                        current <= root;
                        busy <= 1'b1;
                    end
                end
            end else if (current == INVALID_PTR || current >= ARRAY_SIZE ||
                         steps >= ARRAY_SIZE ||
                         keys[current*DATA_WIDTH +: DATA_WIDTH] == INVALID_KEY) begin
                busy <= 1'b0;
                key_position <= INVALID_PTR;
                search_invalid <= 1'b1;
            end else if (keys[current*DATA_WIDTH +: DATA_WIDTH] == search_key) begin
                key_position <= inorder_rank(search_key, keys);
                complete_found <= 1'b1;
                busy <= 1'b0;
            end else begin
                steps <= steps + 1;
                if (search_key < keys[current*DATA_WIDTH +: DATA_WIDTH])
                    current <= left_child[current*PTR_WIDTH +: PTR_WIDTH];
                else
                    current <= right_child[current*PTR_WIDTH +: PTR_WIDTH];
            end
        end
    end
endmodule
