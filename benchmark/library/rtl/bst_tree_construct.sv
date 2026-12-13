module bst_tree_construct #(
    parameter DATA_WIDTH = 16,
    parameter ARRAY_SIZE = 5
) (
    input clk,
    input reset,
    input start,
    input [ARRAY_SIZE*DATA_WIDTH-1:0] data_in,
    output reg [ARRAY_SIZE*DATA_WIDTH-1:0] keys,
    output reg [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] left_child,
    output reg [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] right_child,
    output reg [$clog2(ARRAY_SIZE):0] root,
    output reg done,
    output reg invalid
);
    localparam integer PTR_WIDTH = $clog2(ARRAY_SIZE) + 1;
    localparam [DATA_WIDTH-1:0] INVALID_KEY = {DATA_WIDTH{1'b1}};
    localparam [PTR_WIDTH-1:0] INVALID_PTR = {PTR_WIDTH{1'b1}};

    localparam S_IDLE = 3'd0;
    localparam S_LOAD = 3'd1;
    localparam S_INSERT = 3'd2;
    localparam S_TRAVERSE = 3'd3;
    localparam S_COMPLETE = 3'd4;
    localparam S_INVALID = 3'd5;

    reg [2:0] state;
    reg [ARRAY_SIZE*DATA_WIDTH-1:0] data_copy;
    reg [DATA_WIDTH-1:0] pending_key;
    integer input_index;
    reg [PTR_WIDTH-1:0] next_free_node;
    reg [PTR_WIDTH-1:0] current_node;
    function automatic invalid_input(
        input [ARRAY_SIZE*DATA_WIDTH-1:0] values
    );
        integer i;
        integer j;
        begin
            invalid_input = 1'b0;
            for (i = 0; i < ARRAY_SIZE; i = i + 1) begin
                if (^values[i*DATA_WIDTH +: DATA_WIDTH] === 1'bx)
                    invalid_input = 1'b1;
                if (values[i*DATA_WIDTH +: DATA_WIDTH] == INVALID_KEY)
                    invalid_input = 1'b1;
                for (j = i + 1; j < ARRAY_SIZE; j = j + 1)
                    if (values[i*DATA_WIDTH +: DATA_WIDTH] ==
                        values[j*DATA_WIDTH +: DATA_WIDTH])
                        invalid_input = 1'b1;
            end
        end
    endfunction

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            state <= S_IDLE;
            data_copy <= 0;
            pending_key <= 0;
            input_index <= 0;
            next_free_node <= 0;
            current_node <= 0;
            root <= INVALID_PTR;
            done <= 1'b0;
            invalid <= 1'b0;
            keys <= {ARRAY_SIZE{INVALID_KEY}};
            left_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
            right_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
        end else begin
            case (state)
                S_IDLE: begin
                    done <= 1'b0;
                    invalid <= 1'b0;
                    if (start) begin
                        data_copy <= data_in;
                        input_index <= 0;
                        next_free_node <= 0;
                        root <= INVALID_PTR;
                        keys <= {ARRAY_SIZE{INVALID_KEY}};
                        left_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
                        right_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
                        state <= invalid_input(data_in) ? S_INVALID : S_LOAD;
                    end
                end

                S_LOAD: begin
                    if (input_index < ARRAY_SIZE) begin
                        pending_key <= data_copy[input_index*DATA_WIDTH +: DATA_WIDTH];
                        input_index <= input_index + 1;
                        state <= S_INSERT;
                    end else begin
                        state <= S_COMPLETE;
                    end
                end

                S_INSERT: begin
                    if (root == INVALID_PTR) begin
                        root <= 0;
                        keys[0 +: DATA_WIDTH] <= pending_key;
                        next_free_node <= 1;
                        state <= S_LOAD;
                    end else begin
                        current_node <= root;
                        state <= S_TRAVERSE;
                    end
                end

                S_TRAVERSE: begin
                    if (pending_key < keys[current_node*DATA_WIDTH +: DATA_WIDTH]) begin
                        if (left_child[current_node*PTR_WIDTH +: PTR_WIDTH] == INVALID_PTR) begin
                            left_child[current_node*PTR_WIDTH +: PTR_WIDTH] <= next_free_node;
                            keys[next_free_node*DATA_WIDTH +: DATA_WIDTH] <= pending_key;
                            next_free_node <= next_free_node + 1;
                            state <= S_LOAD;
                        end else begin
                            current_node <= left_child[current_node*PTR_WIDTH +: PTR_WIDTH];
                        end
                    end else begin
                        if (right_child[current_node*PTR_WIDTH +: PTR_WIDTH] == INVALID_PTR) begin
                            right_child[current_node*PTR_WIDTH +: PTR_WIDTH] <= next_free_node;
                            keys[next_free_node*DATA_WIDTH +: DATA_WIDTH] <= pending_key;
                            next_free_node <= next_free_node + 1;
                            state <= S_LOAD;
                        end else begin
                            current_node <= right_child[current_node*PTR_WIDTH +: PTR_WIDTH];
                        end
                    end
                end

                S_COMPLETE: begin
                    done <= 1'b1;
                    invalid <= 1'b0;
                    state <= S_IDLE;
                end

                S_INVALID: begin
                    keys <= {ARRAY_SIZE{INVALID_KEY}};
                    left_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
                    right_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
                    root <= INVALID_PTR;
                    done <= 1'b1;
                    invalid <= 1'b1;
                    state <= S_IDLE;
                end

                default: state <= S_IDLE;
            endcase
        end
    end
endmodule
