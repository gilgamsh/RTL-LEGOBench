# gcd_0007_blind

`WIDTH` is a positive integer parameter (default 8). A zero modulus produces
ciphertext zero; `key_valid` still depends only on the GCD check.

Implement `crypto_accelerator` in `top_interface.v`. On a synchronous active-
high reset clear all outputs. When `start_key_check` is asserted, determine
whether `candidate_e` and `totient` are coprime. Assert `done_key_check` for
the completed check and set `key_valid` iff their GCD is one. For a valid key,
set `ciphertext` to `(plaintext ** candidate_e) % modulus`; for an invalid key,
set it to zero. Assert `done_encryption` with the result. Preserve the CBB
clock/handshake behavior and parameterized `WIDTH`. Sample all operands with
`start_key_check`. Hold `done_key_check` and a valid `key_valid` through
encryption; hold the final status and ciphertext until `start_key_check` is
low, then return to idle.

The complete frozen benchmark library is available and must not be modified.
