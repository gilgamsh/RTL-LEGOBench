# event_storing_0001_hinted

Implement `event_array` in `top_interface.v`, preserving the CBB parameters,
ports, row-major flattening, saturation/overflow counters, bypass behavior, and
selected final-column output. The active-low asynchronous reset clears all
event-storage registers. Do not modify supplied library files.

`i_event` uses MSB-first row-major cell chunks; within each cell's
`[NS_EVT-1:0]` chunk, bit `evt` increments counter `evt`. Overflow enable is
packed with cell `(row,col)` at bit `row*NS_COLS+col`.
When overflow is disabled counters saturate at all ones; when enabled they
wrap modulo `2**NBW_STR`. Bit `i_bypass[row]` controls that physical row; high
passes the preceding row and low selects that row's counter output. Thus the
highest-index non-bypassed row is visible, while all ones selects `i_data`.
`i_data` and stored columns are MSB-first; `i_col_sel` selects the column.
`NS_ROWS`, `NS_COLS`, and `NS_EVT` are powers of two with exact `NBW_*`
address widths.

The library provides the reusable `event_storage` and `column_selector`
helpers. Instantiate them directly; preserve asynchronous active-low reset and
all parameter/port widths. Do not modify supplied library files.
