# 64b66b_codec_0001_hinted

Implement `top_64b66b_codec` with the exact interface in `top_interface.v`.

The design integrates 64b/66b data and control encoding plus decoding. Data words use sync header `01`; non-zero control masks use the control encoding with sync header `10`. The decoder accepts an encoded word when `dec_data_valid_in` is high, reconstructs the 64-bit word and 8-bit control mask, and holds its previous outputs when valid is low. Assert `dec_sync_error` for headers other than `01` or `10`, and assert `dec_error_out` for an unknown control type or a control payload that violates that type's required format.

Reset is active-high synchronous and clears every encoder and decoder output and error flag on a rising edge. Encoder and valid decoder inputs produce their registered results one rising edge later and support one word per cycle. Follow the supplied 64b/66b control-format verification attachment for the supported type mappings.

The complete frozen benchmark library is available. For this task, the relevant reusable modules are `encoder_data_64b66b`, `encoder_control_64b66b`, and `decoder_data_control_64b66b`. You may directly instantiate them or copy their implementations and modify the copies. Do not modify frozen library files.
