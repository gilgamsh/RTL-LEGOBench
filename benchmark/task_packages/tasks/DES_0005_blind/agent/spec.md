# DES_0005_blind

Implement `rtl/des3_enc.sv` with the interface in `top_interface.v`.

The design performs Triple Data Encryption Standard EDE encryption: encrypt the 64-bit input with K1, decrypt with K2, then encrypt with K3. The 192-bit `i_key` is `{K1,K2,K3}` in MSB-first order. `rst_async_n` is an active-low asynchronous reset. Each accepted `i_valid` transfers one block; the output stream preserves order and supports consecutive valid inputs. For every accepted input, `o_valid` is asserted exactly 48 rising edges later and `o_data` is valid when `o_valid` is high.

`NBW_DATA=64` and `NBW_KEY=192` are the supported parameter values and must remain the defaults. Asserting `rst_async_n` clears all in-flight valid transactions immediately, without waiting for a clock edge.

Use the supplied frozen library snapshot, contracts, and verification attachment. Do not modify library files.
