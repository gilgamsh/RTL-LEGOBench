# AES_encryption_decryption_0018_blind

Implement `rtl/padding_top.sv` with the interface in `top_interface.v`. Use AES-256 over 128-bit blocks. Configuration updates for key, IV, cipher mode, padding mode, and counter reset are accepted on their update signals. `i_start` begins one operation; `o_done` indicates completion and `o_data` is the resulting block. `i_encrypt` selects encryption or decryption.

Support ECB, CBC, PCBC, CFB, OFB, and CTR modes. CTR input is `{counter[31:16], iv[111:16], counter[15:0]}`. Support PKCS#7, One-and-Zeroes, ANSI X9.23, and W3C padding (`W3C_BYTE` defaults to `8'hAF`). Reset is active-low asynchronous. Preserve CBB timing and update semantics.
