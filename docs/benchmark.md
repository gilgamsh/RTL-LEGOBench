# HiComposerBench public benchmark

## Goal

Evaluate AI/agent RTL submissions against fixed task specs, a frozen reusable library, and private functional scorers.

## Agent-visible package

Each snapshot under `benchmark/task_packages/tasks/<task>_<variant>/agent/` provides:

| Path | Role |
|------|------|
| `spec.md` | Task specification |
| `top_interface.v` | Required top ports/parameters |
| `library/` | Symlink to the frozen shared library |
| `context/` | Hinted only: original task context |
| `public_smoke/` | Optional small public checks |
| `candidate/` | Writable submission directory |

Prepare a workspace with `benchmark/scripts/prepare_workspace.py` (copies the snapshot, dereferences symlinks, marks library/context read-only).

## Library

`benchmark/library` is a frozen, hash-pinned RTL library (`manifest.json` `view_hash`). Candidates may instantiate library modules or copy-and-modify into `candidate/`. Do not modify the frozen library tree.

## Scoring

```text
benchmark/evaluator/<task>/run.sh <candidate-dir>
```

or:

```text
python3 benchmark/scripts/evaluate.py <task> <candidate-dir>
```

Scorers resolve `filelist.f` entries: `library/...` from the shared library (manifest-gated), other relative paths from the candidate root. Absolute paths and library shadowing are rejected.

## Blind vs hinted

Same library, interface, and evaluator. Blind omits `context/` and module-reuse hints. Hinted keeps both.

## Integrity

`RELEASE_MANIFEST.json` lists every shipped file hash. `benchmark/scripts/verify_release.py` rechecks hashes, library view hash, packages, and empty-candidate failure.
