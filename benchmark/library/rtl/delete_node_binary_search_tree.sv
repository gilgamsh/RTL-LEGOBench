module delete_node_binary_search_tree #(
    parameter DATA_WIDTH = 16,
    parameter ARRAY_SIZE = 5
) (
    input  wire clk,
    input  wire reset,
    input  wire start,
    input  wire [DATA_WIDTH-1:0] delete_key,
    input  wire [$clog2(ARRAY_SIZE):0] root,
    input  wire [ARRAY_SIZE*DATA_WIDTH-1:0] keys,
    input  wire [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] left_child,
    input  wire [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] right_child,
    output reg  [ARRAY_SIZE*DATA_WIDTH-1:0] modified_keys,
    output reg  [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] modified_left_child,
    output reg  [ARRAY_SIZE*($clog2(ARRAY_SIZE)+1)-1:0] modified_right_child,
    output reg  complete_deletion,
    output reg  delete_invalid
);
    localparam integer PTR_WIDTH = $clog2(ARRAY_SIZE) + 1;
    localparam [DATA_WIDTH-1:0] INVALID_KEY = {DATA_WIDTH{1'b1}};
    localparam [PTR_WIDTH-1:0] INVALID_PTR = {PTR_WIDTH{1'b1}};

    reg [ARRAY_SIZE*DATA_WIDTH-1:0] next_keys;
    reg [ARRAY_SIZE*PTR_WIDTH-1:0] next_left;
    reg [ARRAY_SIZE*PTR_WIDTH-1:0] next_right;
    reg result_valid;
    integer current;
    integer parent;
    integer node;
    reg [PTR_WIDTH-1:0] left_node;
    reg [PTR_WIDTH-1:0] right_node;
    reg [PTR_WIDTH-1:0] successor;
    reg [PTR_WIDTH-1:0] successor_parent;
    reg [PTR_WIDTH-1:0] replacement;
    integer step;

    always @* begin
        next_keys = keys;
        next_left = left_child;
        next_right = right_child;
        result_valid = 1'b0;
        current = 32'(root);
        parent = -1;
        node = -1;
        left_node = INVALID_PTR;
        right_node = INVALID_PTR;
        successor = INVALID_PTR;
        successor_parent = INVALID_PTR;
        replacement = INVALID_PTR;

        for (step = 0; step < ARRAY_SIZE; step = step + 1) begin
            if (node < 0 && current >= 0 && current < ARRAY_SIZE &&
                keys[current*DATA_WIDTH +: DATA_WIDTH] != INVALID_KEY) begin
                if (keys[current*DATA_WIDTH +: DATA_WIDTH] == delete_key) begin
                    node = current;
                    result_valid = 1'b1;
                end else begin
                    parent = current;
                    if (delete_key < keys[current*DATA_WIDTH +: DATA_WIDTH])
                        current = 32'(
                            left_child[current*PTR_WIDTH +: PTR_WIDTH]);
                    else
                        current = 32'(
                            right_child[current*PTR_WIDTH +: PTR_WIDTH]);
                end
            end
        end

        if (result_valid) begin
            left_node = next_left[node*PTR_WIDTH +: PTR_WIDTH];
            right_node = next_right[node*PTR_WIDTH +: PTR_WIDTH];

            if (left_node == INVALID_PTR && right_node == INVALID_PTR) begin
                next_keys[node*DATA_WIDTH +: DATA_WIDTH] = INVALID_KEY;
                next_left[node*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                next_right[node*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                if (parent >= 0) begin
                    if (next_left[parent*PTR_WIDTH +: PTR_WIDTH] == node[PTR_WIDTH-1:0])
                        next_left[parent*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                    if (next_right[parent*PTR_WIDTH +: PTR_WIDTH] == node[PTR_WIDTH-1:0])
                        next_right[parent*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                end
            end else if (left_node != INVALID_PTR && right_node == INVALID_PTR) begin
                next_keys[node*DATA_WIDTH +: DATA_WIDTH] =
                    next_keys[left_node*DATA_WIDTH +: DATA_WIDTH];
                next_left[node*PTR_WIDTH +: PTR_WIDTH] =
                    next_left[left_node*PTR_WIDTH +: PTR_WIDTH];
                next_right[node*PTR_WIDTH +: PTR_WIDTH] =
                    next_right[left_node*PTR_WIDTH +: PTR_WIDTH];
                next_keys[left_node*DATA_WIDTH +: DATA_WIDTH] = INVALID_KEY;
                next_left[left_node*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                next_right[left_node*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
            end else if (left_node == INVALID_PTR && right_node != INVALID_PTR) begin
                next_keys[node*DATA_WIDTH +: DATA_WIDTH] =
                    next_keys[right_node*DATA_WIDTH +: DATA_WIDTH];
                next_left[node*PTR_WIDTH +: PTR_WIDTH] =
                    next_left[right_node*PTR_WIDTH +: PTR_WIDTH];
                next_right[node*PTR_WIDTH +: PTR_WIDTH] =
                    next_right[right_node*PTR_WIDTH +: PTR_WIDTH];
                next_keys[right_node*DATA_WIDTH +: DATA_WIDTH] = INVALID_KEY;
                next_left[right_node*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                next_right[right_node*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
            end else begin
                successor = right_node;
                successor_parent = node[PTR_WIDTH-1:0];
                for (step = 0; step < ARRAY_SIZE; step = step + 1) begin
                    if (successor < ARRAY_SIZE &&
                        next_left[successor*PTR_WIDTH +: PTR_WIDTH] != INVALID_PTR) begin
                        successor_parent = successor;
                        successor = next_left[successor*PTR_WIDTH +: PTR_WIDTH];
                    end
                end
                next_keys[node*DATA_WIDTH +: DATA_WIDTH] =
                    next_keys[successor*DATA_WIDTH +: DATA_WIDTH];
                replacement = next_right[successor*PTR_WIDTH +: PTR_WIDTH];
                if (next_left[successor_parent*PTR_WIDTH +: PTR_WIDTH] == successor)
                    next_left[successor_parent*PTR_WIDTH +: PTR_WIDTH] = replacement;
                else
                    next_right[successor_parent*PTR_WIDTH +: PTR_WIDTH] = replacement;
                next_keys[successor*DATA_WIDTH +: DATA_WIDTH] = INVALID_KEY;
                next_left[successor*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
                next_right[successor*PTR_WIDTH +: PTR_WIDTH] = INVALID_PTR;
            end
        end
    end

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            modified_keys <= {ARRAY_SIZE{INVALID_KEY}};
            modified_left_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
            modified_right_child <= {ARRAY_SIZE*PTR_WIDTH{1'b1}};
            complete_deletion <= 1'b0;
            delete_invalid <= 1'b0;
        end else begin
            complete_deletion <= 1'b0;
            delete_invalid <= 1'b0;
            if (start) begin
                if (result_valid) begin
                    modified_keys <= next_keys;
                    modified_left_child <= next_left;
                    modified_right_child <= next_right;
                    complete_deletion <= 1'b1;
                end else begin
                    modified_keys <= keys;
                    modified_left_child <= left_child;
                    modified_right_child <= right_child;
                    delete_invalid <= 1'b1;
                end
            end
        end
    end
endmodule
