# sorter_0026

Implement `order_matching_engine` with the exact interface in
`top_interface.v`. Select the lowest-latency supplied sorting implementation
and use that same algorithm for both eight-element vectors. Element 0 occupies
the least-significant `PRICE_WIDTH` bits. Sort ascending, compare the highest
bid with the lowest ask, and report the highest bid only when the captured
`circuit_breaker` is low and bid is at least ask; otherwise return no match
and price zero.

Capture orders and breaker on the rising edge accepting `start`. Assert
`done` for one cycle exactly one clock after both sorters complete: 13 rising
edges after acceptance for the selected frozen sorter. `rst` is asynchronous
active high. `PRICE_WIDTH` is positive.

The complete frozen benchmark library is available. The measured
lowest-latency choice is `brick_sorting_engine`; instantiate it twice with
`N=8` and `WIDTH=PRICE_WIDTH`. Do not modify frozen files.
