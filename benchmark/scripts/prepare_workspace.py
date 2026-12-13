#!/usr/bin/env python3
"""Copy a task-package snapshot into an agent workspace."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import shutil
import sys


def _repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def _make_read_only(path: Path) -> None:
    if path.is_symlink():
        return
    if path.is_dir():
        for child in path.rglob("*"):
            if child.is_symlink():
                continue
            mode = 0o555 if child.is_dir() else 0o444
            child.chmod(mode)
        path.chmod(0o555)
    elif path.is_file():
        path.chmod(0o444)


def prepare(task_id: str, variant: str, output: Path) -> Path:
    if variant not in {"blind", "hinted"}:
        raise SystemExit("variant must be blind or hinted")
    root = _repo_root()
    snapshot = root / "benchmark/task_packages/tasks" / f"{task_id}_{variant}"
    package_path = snapshot / "package.json"
    if not package_path.is_file():
        raise SystemExit(f"unknown task package: {task_id}_{variant}")
    package = json.loads(package_path.read_text(encoding="utf-8"))
    agent_src = snapshot / package.get("agent_root", "agent")
    if not agent_src.is_dir():
        raise SystemExit(f"missing agent snapshot: {agent_src}")

    if output.exists():
        raise SystemExit(f"output already exists: {output}")
    output.mkdir(parents=True)
    agent = output / "agent"
    shutil.copytree(agent_src, agent, symlinks=False, dirs_exist_ok=False)

    # Frozen library and context are read-only; candidate stays writable.
    for name in ("library", "context", "public_smoke"):
        path = agent / name
        if path.exists():
            _make_read_only(path)
    for name in ("README.md", "spec.md", "top_interface.v"):
        path = agent / name
        if path.is_file():
            path.chmod(0o444)

    candidate = agent / "candidate"
    candidate.mkdir(parents=True, exist_ok=True)
    rtl = candidate / "rtl"
    rtl.mkdir(parents=True, exist_ok=True)
    # Ensure writable after copytree.
    for path in candidate.rglob("*"):
        if path.is_dir():
            path.chmod(0o755)
        elif path.is_file():
            path.chmod(0o644)
    candidate.chmod(0o755)
    rtl.chmod(0o755)

    meta = {
        "task_id": task_id,
        "variant": variant,
        "candidate_path": package["candidate_path"],
        "snapshot_hash": package.get("snapshot_hash"),
        "library_hash": package.get("library_hash"),
        "context_hash": package.get("context_hash"),
    }
    (output / "workspace.json").write_text(
        json.dumps(meta, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    return agent


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("task_id")
    parser.add_argument("variant", choices=("blind", "hinted"))
    parser.add_argument("output", type=Path)
    args = parser.parse_args(argv)
    agent = prepare(args.task_id, args.variant, args.output)
    print(agent)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
