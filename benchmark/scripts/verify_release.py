#!/usr/bin/env python3
"""Public integrity checks for a HiComposerBench release tree."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def calculate_view_hash(files: list[dict[str, str]]) -> str:
    digest = hashlib.sha256()
    for entry in files:
        digest.update(entry["path"].encode("utf-8"))
        digest.update(b"\0")
        digest.update(entry["sha256"].encode("ascii"))
        digest.update(b"\n")
    return digest.hexdigest()


def verify_manifest(root: Path) -> None:
    manifest_path = root / "RELEASE_MANIFEST.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    files = manifest["files"]
    errors: list[str] = []
    for relative, expected in sorted(files.items()):
        path = root / relative
        if not path.is_file() and not path.is_symlink():
            errors.append(f"missing: {relative}")
            continue
        if path.is_symlink():
            actual = path.readlink().as_posix()
            digest = hashlib.sha256(actual.encode("utf-8")).hexdigest()
        else:
            digest = sha256_file(path)
        if digest != expected:
            errors.append(f"hash mismatch: {relative}")
    on_disk = {
        path.relative_to(root).as_posix()
        for path in root.rglob("*")
        if (path.is_file() or path.is_symlink())
        and not str(path.relative_to(root)).startswith(".git/")
        and "__pycache__" not in path.parts
        and not path.name.endswith(".pyc")
    }
    # Manifest metadata file is intentionally not self-hashed.
    on_disk.discard("RELEASE_MANIFEST.json")
    expected_set = set(files)
    extra = sorted(on_disk - expected_set)
    missing = sorted(expected_set - on_disk)
    if extra:
        errors.append(f"extra files: {extra[:20]}")
    if missing:
        errors.append(f"missing files: {missing[:20]}")
    if errors:
        raise SystemExit("manifest verification failed:\n" + "\n".join(errors))


def verify_library(root: Path) -> None:
    library = root / "benchmark/library"
    manifest = json.loads((library / "manifest.json").read_text(encoding="utf-8"))
    files = []
    for entry in manifest["files"]:
        relative = entry["path"]  # e.g. library/rtl/foo.sv
        path = root / "benchmark" / relative
        if not path.is_file():
            raise SystemExit(f"library file missing: {relative}")
        digest = sha256_file(path)
        if digest != entry["sha256"]:
            raise SystemExit(f"library hash mismatch: {relative}")
        files.append({"path": relative, "sha256": digest})
    files.sort(key=lambda item: item["path"])
    view = calculate_view_hash(files)
    if view != manifest["view_hash"]:
        raise SystemExit(
            f"library view_hash mismatch: got {view}, expected {manifest['view_hash']}"
        )


def verify_packages(root: Path) -> list[str]:
    tasks_dir = root / "benchmark/task_packages/tasks"
    task_ids: list[str] = []
    for package_path in sorted(tasks_dir.glob("*/package.json")):
        package = json.loads(package_path.read_text(encoding="utf-8"))
        task_id = package["task_id"]
        variant = package["variant"]
        if variant == "blind":
            task_ids.append(task_id)
        agent = package_path.parent / package.get("agent_root", "agent")
        library = agent / "library"
        if not library.exists():
            raise SystemExit(f"missing library link: {library}")
        if package.get("context_hash"):
            context = agent / "context"
            if package.get("context_empty"):
                # Empty context may be an empty directory (no tracked files).
                if context.is_symlink() or context.is_dir():
                    pass
                else:
                    raise SystemExit(f"missing empty context: {context}")
            elif not context.exists():
                raise SystemExit(f"missing context: {context}")
        elif (agent / "context").exists():
            raise SystemExit(f"blind package must not expose context: {agent}")
        evaluator = root / "benchmark/evaluator" / task_id / "run.sh"
        if not evaluator.is_file():
            raise SystemExit(f"missing evaluator run.sh for {task_id}")
    return sorted(set(task_ids))


def empty_candidate_fail(root: Path, task_ids: list[str]) -> None:
    tasks_dir = root / "benchmark/task_packages/tasks"
    failures: list[str] = []
    for task_id in task_ids:
        package = json.loads(
            (tasks_dir / f"{task_id}_blind" / "package.json").read_text(encoding="utf-8")
        )
        agent = tasks_dir / f"{task_id}_blind" / "agent"
        top_interface = agent / "top_interface.v"
        candidate_path = package["candidate_path"]
        with tempfile.TemporaryDirectory(prefix=f"empty_{task_id}_") as tmp:
            candidate = Path(tmp) / "candidate"
            (candidate / "rtl").mkdir(parents=True)
            target = candidate / candidate_path
            target.parent.mkdir(parents=True, exist_ok=True)
            if top_interface.is_file():
                target.write_bytes(top_interface.read_bytes())
            else:
                target.write_text("// empty candidate\n", encoding="utf-8")
            (candidate / "filelist.f").write_text(candidate_path + "\n", encoding="utf-8")
            result = subprocess.run(
                [
                    "bash",
                    str(root / "benchmark/evaluator" / task_id / "run.sh"),
                    str(candidate),
                ],
                capture_output=True,
                text=True,
                timeout=300,
            )
            if result.returncode == 0:
                failures.append(task_id)
    if failures:
        raise SystemExit(
            "empty candidate unexpectedly passed: " + ", ".join(failures)
        )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--root",
        type=Path,
        default=Path(__file__).resolve().parents[2],
        help="public release root",
    )
    parser.add_argument(
        "--skip-empty-candidate",
        action="store_true",
        help="skip the empty-candidate FAIL sweep",
    )
    args = parser.parse_args(argv)
    root = args.root.resolve()
    print("verify_manifest...")
    verify_manifest(root)
    print("verify_library...")
    verify_library(root)
    print("verify_packages...")
    task_ids = verify_packages(root)
    print(f"tasks: {len(task_ids)}")
    if not args.skip_empty_candidate:
        print("empty_candidate_fail...")
        empty_candidate_fail(root, task_ids)
    print("verify_release: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
