# sorter_0016

Implement `order_matching_engine` with the exact interface in `top_interface.v`. Accept eight bid prices and eight ask prices in flat vectors, with element 0 in the least-significant `PRICE_WIDTH` bits. Sort each set in ascending order and select the highest bid and lowest ask. When the best bid is at least the best ask, assert `match_valid` and report the best ask as `matched_price`; otherwise deassert `match_valid` and report zero as `matched_price`. A rising edge with `start` high launches one operation. Assert `done` exactly 21 rising edges after that acceptance edge and keep `latency_error` low for this correct latency. Reset is asynchronous active-high. `PRICE_WIDTH` defaults to 16 and must support other positive widths.

The frozen library contains the related `sorting_engine` module. Directly instantiate two `sorting_engine` instances with `WIDTH=PRICE_WIDTH`, one for bids and one for asks. Do not modify frozen library files.
