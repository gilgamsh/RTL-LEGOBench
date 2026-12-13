# DES_0007_hinted

Implement the `des3_dec` module in `top_interface.v`.

The module performs Triple Data Encryption Standard EDE decryption: decrypt the
64-bit input block with K3, encrypt the result with K2, then decrypt with K1.
The 192-bit key is `{K1,K2,K3}` in MSB-first order.

`rst_async_n` is an active-low asynchronous reset.  After reset, `o_done` is
high.  A request is accepted only when `i_start` is high while `o_done` is
high; requests presented while busy are ignored.  An accepted request produces
its plaintext exactly 48 rising clock edges later.  At completion `o_done`
becomes high and `o_data` remains stable until the next completed request.

`NBW_DATA=64` and `NBW_KEY=192` are the supported parameter values and must
remain the defaults.  Asserting reset immediately aborts work, sets `o_done`
high, and clears `o_data`, without waiting for a clock edge.

The frozen library contains the fully pipelined `des_enc` and `des_dec`
building blocks.  Directly instantiate them behind start/done control; their
contracts define the 16-cycle valid-stream and asynchronous-reset behavior.
Use the supplied library snapshot and do not modify library files.
