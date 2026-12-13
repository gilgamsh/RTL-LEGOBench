# Promoted CBB library

The `benchmark2` library adds all 121 admitted candidate CBB modules and their
two simulation-cell dependencies. Candidate task specifications and evaluators
are not part of this promotion.

Each CBB has a contract at `contracts/<module>.json` and independent architecture
and timed companions at `sc/pairs/<module>/`. Each pair owns its specialized
helpers. The two support cells are dependency models, not standalone CBB entries.

`promotion.json` records the original candidate revision, per-file source and
destination paths, source hashes, retained licenses, and any normalized RTL hash.
The candidate directory remains the original source archive. Files under
`tests/`, `provenance/`, and `third_party/` retain their original bytes and paths
relative to that archive; the promotion record maps them into this library.

Run from any directory, including inside a materialized agent library:

```bash
python3 <library>/verify/cbb/run.py
python3 <library>/verify/cbb/run.py --systemc
bash <library>/sc/run_pair.sh <library>/sc/pairs/common_sync_fifo /tmp/fifo-check
```

The first command verifies source hashes, contract/pair completeness and the
60 original Icarus functional regressions plus Verilator lint. `--systemc` also
compiles and runs every selected per-module M_A/M_P and RTL comparison. Optional
positional component IDs select a subset. Build products are excluded from the
frozen manifest and newly materialized agent views.
The public runner builds in temporary writable directories, so it also works
when the materialized library itself is read-only. `run_pair.sh` accepts an
optional work directory for the same purpose.

## Validation boundary

The per-pair `params` and verification scope state the checked specialization.
Finite directed/random simulations do not prove every legal RTL parameter or
input sequence. Fixed SystemC specializations reject unsupported parameter
changes; extending a model requires new validation. CDC models check digital
event order, not metastability or physical implementation properties.

## RTL normalization

`pi_nco` adds a signed PI correction to an unsigned base frequency. Upstream
treated a negative sum as unsigned overflow and saturated it to the maximum
frequency. The promoted copy clamps negative requests to zero while preserving
positive saturation and pipeline latency. The corrected mathematical oracle
rejects the original RTL at vector 18; the same 1024-vector test passes after the
fix. Original source and normalized hashes are both retained in `promotion.json`.

Comparisons with earlier benchmark runs must record the new library view hash:
the available reusable modules, contracts, and models have changed.
