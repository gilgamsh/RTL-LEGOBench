module binary_search_tree_sort #(
    parameter DATA_WIDTH = 16,
    parameter ARRAY_SIZE = 5
) (
    input clk,
    input reset,
    input start,
    input [$clog2(ARRAY_SIZE):0] root,
    input [ARRAY_SIZE*DATA_WIDTH-1:0] keys,
    input [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] left_child,
    input [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] right_child,
    output reg [ARRAY_SIZE*DATA_WIDTH-1:0] sorted_out,
    output reg done,
    output reg invalid
);
    localparam integer PTR_WIDTH = $clog2(ARRAY_SIZE) + 1;
    localparam [DATA_WIDTH-1:0] INVALID_KEY = {DATA_WIDTH{1'b1}};
    localparam [PTR_WIDTH-1:0] INVALID_PTR = {PTR_WIDTH{1'b1}};

    localparam S_IDLE = 3'd0;
    localparam S_INIT = 3'd1;
    localparam S_LEFT = 3'd2;
    localparam S_PROCESS = 3'd3;
    localparam S_RIGHT = 3'd4;

    reg [2:0] state;
    reg [ARRAY_SIZE*PTR_WIDTH-1:0] stack;
    integer sp;
    integer output_index;
    reg [PTR_WIDTH-1:0] current_node;

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            state <= S_IDLE;
            stack <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
            sp <= 0;
            output_index <= 0;
            current_node <= INVALID_PTR;
            sorted_out <= {ARRAY_SIZE{INVALID_KEY}};
            done <= 1'b0;
            invalid <= 1'b0;
        end else begin
            case (state)
                S_IDLE: begin
                    done <= 1'b0;
                    invalid <= 1'b0;
                    if (start) begin
                        stack <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
                        sp <= 0;
                        output_index <= 0;
                        sorted_out <= {ARRAY_SIZE{INVALID_KEY}};
                        state <= S_INIT;
                    end
                end

                S_INIT: begin
                    if (root == INVALID_PTR) begin
                        invalid <= 1'b1;
                        state <= S_IDLE;
                    end else begin
                        current_node <= root;
                        state <= S_LEFT;
                    end
                end

                S_LEFT: begin
                    if (current_node != INVALID_PTR) begin
                        if (current_node < ARRAY_SIZE && sp < ARRAY_SIZE) begin
                            stack[sp*PTR_WIDTH +: PTR_WIDTH] <= current_node;
                            sp <= sp + 1;
                            current_node <= left_child[current_node*PTR_WIDTH +: PTR_WIDTH];
                        end else begin
                            invalid <= 1'b1;
                            state <= S_IDLE;
                        end
                    end else begin
                        state <= S_PROCESS;
                    end
                end

                S_PROCESS: begin
                    if (sp > 0) begin
                        sp <= sp - 1;
                        current_node <= stack[(sp-1)*PTR_WIDTH +: PTR_WIDTH];
                        sorted_out[output_index*DATA_WIDTH +: DATA_WIDTH] <=
                            keys[stack[(sp-1)*PTR_WIDTH +: PTR_WIDTH]*DATA_WIDTH +: DATA_WIDTH];
                        output_index <= output_index + 1;
                        state <= S_RIGHT;
                    end else begin
                        done <= 1'b1;
                        state <= S_IDLE;
                    end
                end

                S_RIGHT: begin
                    current_node <= right_child[current_node*PTR_WIDTH +: PTR_WIDTH];
                    state <= S_LEFT;
                end

                default: state <= S_IDLE;
            endcase
        end
    end
endmodule
