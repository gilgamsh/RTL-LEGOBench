# Hi-RTL-LEGOBench (old name: HiComposerBench) (public release)

Paper benchmark for evaluating AI/agent-generated RTL/HDL implementations with a frozen reusable RTL library.

This tree is a **standalone cloneable artifact**. It contains task definitions, agent-visible packages, the frozen library, and scoring entry points. It does **not** contain CVDP restoration audits, private passing fixtures, or reference solutions used only for maintainer checks.

## Layout

```text
benchmark/
  library/                 # frozen reusable RTL + contracts + SystemC pairs
  task_packages/tasks/     # 32 tasks × blind/hinted agent snapshots
  task_packages/objects/context/  # hinted context blobs (content-addressed)
  evaluator/<task>/        # scoring: run.sh + check_submission.py + testbenches
  scripts/
    prepare_workspace.py   # materialize an agent workspace
    evaluate.py            # score a candidate
    verify_release.py      # integrity checks for this tree
docs/benchmark.md
RELEASE_MANIFEST.json      # path → sha256 inventory
```

## Requirements

- Python 3.10+
- Icarus Verilog (`iverilog`, `vvp`)
- Git checkout that preserves symlinks (Linux/macOS; WSL OK)
- For `DES_0005` only: `cocotb` + `cocotb-tools` (optional if you skip that task)

## Quick start

```bash
# 1) Prepare a writable agent workspace (blind or hinted)
python3 benchmark/scripts/prepare_workspace.py uart_0001 blind /tmp/uart_ws

# 2) Implement the candidate under:
#      /tmp/uart_ws/agent/candidate/
#    Keep filelist.f relative. Shared deps use library/... paths.

# 3) Score
python3 benchmark/scripts/evaluate.py uart_0001 /tmp/uart_ws/agent/candidate
```

Exit code `0` and JSON `"pass": true` means the private functional evaluator accepted the submission.

## Variants

| Variant | `context/` | Library module hints in `spec.md` |
|---------|------------|-----------------------------------|
| `blind` | absent     | no per-module reuse hints         |
| `hinted`| present    | lists reusable library modules    |

Both variants share the same frozen `benchmark/library`, `top_interface.v`, and `public_smoke/` (when present).

## Public smoke

When a package includes `agent/public_smoke/`, run:

```bash
agent/public_smoke/run.sh agent/candidate
```

Smoke is feedback only. The private evaluator under `benchmark/evaluator/<task>/run.sh` is authoritative.

## Verify this release

```bash
python3 benchmark/scripts/verify_release.py
```

Checks `RELEASE_MANIFEST.json` hashes, library `view_hash`, package/evaluator presence, and that an empty/stub candidate **fails** all 32 tasks.

## Scoring notes

- Most tasks score with Icarus + a functional testbench only.
- Four tasks ship a differential oracle used by the testbench (`AES_encryption_decryption_0018`, `swizzler_0005`, `phase_rotation_0010`, `phase_rotation_0028`).
- `rvx_0004` ships firmware stimulus `private/gpio_test.hex` (not an RTL answer).

## License

See [LICENSE](LICENSE). Some hinted context and library RTL originate from upstream CVDP/`no_commercial` sources; confirm redistribution terms for your use case before commercial redistribution.
