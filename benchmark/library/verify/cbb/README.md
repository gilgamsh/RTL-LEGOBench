# Verified Candidate CBB Library

This directory is the publishable candidate boundary. It contains:

- hash-pinned, selectively verified online CBB sources;
- a strictly scanned clean Legacy module;
- independently authored reusable RTL;
- self-checking tests and retained third-party license text.

Private legacy corpus material is excluded from this directory and from Git.
Renaming a private module is not accepted as sanitization.

## Contents

| Source group | CBB modules | Coverage |
|---|---:|---|
| TinyCBB | 69 | 23 component regressions: arithmetic, arbitration, CDC, ECC, FIFO, FIR/NCO, I2C/SPI, conversions |
| GitHub CBB | 18 | 6 independent regressions: encoding, arbitration, CDC, ID pool, mux, ready/valid slices |
| HiComposerBench authored | 4 | FIFO, ready/valid register, dual-port RAM, saturating counter |
| Clean Legacy | 1 | Divide-by-two clock, with two generic simulation cell models |
| Independent generalizations | 29 | Stream composition, diagnostics, clock/reset control, integrity, memory initialization, scheduling, and resource tracking |

Total: **121 CBB modules**, 2 support modules, 60 self-checking functional
regressions, and 219 hash-pinned candidate files.

The tests cover the parameterizations recorded in `manifest.json`. They do not
constitute a proof for every legal parameter combination or physical CDC use.

## Sources

| Source | Pinned commit | License | Decision |
|---|---|---|---|
| `https://gitee.com/windy-cloudboy/tinycbb` | `f960efe1e60ceb5ca0178509b5eb05d23b02e40e` | MIT | Selected files imported with exact hashes |
| `https://github.com/liuguanjie11/cbb` | `6eea8a04120e34fab8da7336652fe745f9314a09` | No license found | 18 non-overlapping modules imported under project policy |
| HiComposerBench authored blocks | This worktree | MIT | Original implementations |
| Clean Legacy pool | Source hash pinned | No license required by project policy | 1 complete zero-`nw*` module imported |

License state is recorded but is not an admission blocker under the confirmed
project policy. The GitHub source had one module-name overlap (`bin2gray`), so
that file was skipped. Three GitHub files carry explicit, hash-recorded local
fixes for a missing module name, an unknown parameter, and a destination-reset
bug.

The Legacy scan examined 176 RTL files. Nine files contained no `nw*` token;
seven were headerless fragments and one was an incomplete `[MISSING]` shell.
Only the remaining complete module was imported. No Legacy specifications,
summaries, reports, or renamed internal source are present here.

Twenty-nine `common_*` modules are independent specification-first implementations
of standard reusable hardware patterns. Their 26 public contracts are under
`contracts/authored/`; public provenance records that no source code or source
interface was reused. These are new designs, not renamed or translated copies.

## Verify

```bash
python3 benchmark/scripts/verify_candidate_cbb.py
```

The command verifies source/provenance hashes, module-name and exact-content
deduplication against `benchmark/library`, the strict Legacy privacy boundary,
all Icarus self-checking simulations, and Verilator lint.

To reproduce the approved third-party import from a pinned checkout:

```bash
python3 benchmark/scripts/import_public_cbb.py --checkout /path/to/tinycbb --check
python3 benchmark/scripts/import_additional_cbb.py \
  --github-checkout /path/to/github-cbb \
  --legacy-root /path/to/cbb_code_gen_fix \
  --check
```
