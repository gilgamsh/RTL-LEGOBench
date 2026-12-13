#!/usr/bin/env python3
"""Run the private evaluator for one task against a candidate directory."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import subprocess
import sys


def _repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def evaluate(task_id: str, candidate: Path, timeout: int = 600) -> dict[str, object]:
    root = _repo_root()
    runner = root / "benchmark/evaluator" / task_id / "run.sh"
    if not runner.is_file():
        raise SystemExit(f"missing evaluator: {task_id}")
    candidate = candidate.resolve()
    if not candidate.is_dir():
        raise SystemExit(f"candidate is not a directory: {candidate}")
    result = subprocess.run(
        ["bash", str(runner), str(candidate)],
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    log = (result.stdout or "") + (result.stderr or "")
    return {
        "task": task_id,
        "pass": result.returncode == 0,
        "returncode": result.returncode,
        "log": log,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("task_id")
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--timeout", type=int, default=600)
    args = parser.parse_args(argv)
    payload = evaluate(args.task_id, args.candidate, timeout=args.timeout)
    print(json.dumps(payload, indent=2, ensure_ascii=False))
    return 0 if payload["pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
