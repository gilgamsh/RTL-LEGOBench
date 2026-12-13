#!/usr/bin/env python3
from __future__ import annotations

import hashlib
import json
import pathlib
import re
import subprocess
import tempfile


TOP_MODULE = re.compile(r"(?m)^\s*module\s+async_fifo\b")


def sha256(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load_library_manifest(root: pathlib.Path) -> tuple[dict[str, str], str]:
    manifest_path = root / "library/manifest.json"
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise SystemExit(f"invalid library manifest: {error}") from error
    if manifest.get("schema") != "library_manifest/v1":
        raise SystemExit("unsupported library manifest schema")

    files = manifest.get("files")
    if not isinstance(files, list):
        raise SystemExit("library manifest files must be a list")
    allowed: dict[str, str] = {}
    for item in files:
        if not isinstance(item, dict):
            raise SystemExit("invalid library manifest file entry")
        path, digest = item.get("path"), item.get("sha256")
        if not isinstance(path, str) or not isinstance(digest, str):
            raise SystemExit("invalid library manifest path or digest")
        if path in allowed:
            raise SystemExit(f"duplicate library manifest path: {path}")
        if not path.startswith(
            ("library/rtl/", "library/contracts/", "library/verify/", "library/sc/")
        ):
            raise SystemExit(f"invalid public library manifest path: {path}")
        allowed[path] = digest

    view = hashlib.sha256()
    for path in sorted(allowed):
        view.update(path.encode("utf-8"))
        view.update(b"\0")
        view.update(allowed[path].encode("ascii"))
        view.update(b"\n")
    view_hash = view.hexdigest()
    if manifest.get("view_hash") != view_hash:
        raise SystemExit("library manifest view_hash mismatch")
    return allowed, view_hash


def resolve_filelist(candidate: pathlib.Path, root: pathlib.Path) -> list[pathlib.Path]:
    filelist = candidate / "filelist.f"
    if not filelist.is_file():
        raise SystemExit("missing filelist.f")

    entries = []
    for raw in filelist.read_text(encoding="utf-8").splitlines():
        entry = raw.strip()
        if entry and not entry.startswith("#"):
            entries.append(entry)
    if not entries:
        raise SystemExit("filelist.f is empty")
    if any(pathlib.Path(entry).is_absolute() for entry in entries):
        raise SystemExit("absolute path in filelist")

    allowed, _ = load_library_manifest(root)
    library = (root / "library").resolve()
    files: list[pathlib.Path] = []
    for entry in entries:
        if entry.startswith("library/"):
            shadow = candidate / entry
            if shadow.exists():
                raise SystemExit(f"candidate shadows frozen library path: {entry}")
            if entry not in allowed:
                raise SystemExit(f"library file is not in the shared manifest: {entry}")
            shared = (root / entry).resolve()
            if not shared.is_file() or library not in shared.parents:
                raise SystemExit(f"missing/disallowed library file: {entry}")
            if sha256(shared) != allowed[entry]:
                raise SystemExit(f"frozen library modified: {entry}")
            files.append(shared)
            continue

        local = (candidate / entry).resolve()
        if not local.is_file() or candidate not in local.parents:
            raise SystemExit(f"missing/disallowed candidate file: {entry}")
        files.append(local)

    if len(files) != len(set(files)):
        raise SystemExit("duplicate filelist entry")
    return files


def main(candidate: pathlib.Path) -> int:
    candidate = candidate.resolve()
    root = pathlib.Path(__file__).resolve().parents[2]
    files = resolve_filelist(candidate, root)

    top = (candidate / "rtl/async_fifo.sv").resolve()
    if not top.is_file() or candidate not in top.parents:
        raise SystemExit("missing rtl/async_fifo.sv")
    if top not in files:
        raise SystemExit("candidate top is not present in filelist.f")
    declarations = sum(
        len(TOP_MODULE.findall(path.read_text(encoding="utf-8", errors="ignore")))
        for path in files
    )
    if declarations != 1 or not TOP_MODULE.search(top.read_text(encoding="utf-8")):
        raise SystemExit("filelist must contain exactly one candidate async_fifo module")

    tb = pathlib.Path(__file__).with_name("tb_functional.sv")
    with tempfile.TemporaryDirectory(prefix="fifo0006_") as temp_dir:
        for address_width in (1, 2):
            output = pathlib.Path(temp_dir) / f"sim{address_width}.out"
            build = subprocess.run(
                [
                    "iverilog",
                    "-g2012",
                    "-s",
                    "tb",
                    f"-Ptb.AW={address_width}",
                    "-o",
                    str(output),
                    *map(str, files),
                    str(tb),
                ],
                capture_output=True,
                text=True,
            )
            if build.returncode:
                raise SystemExit("iverilog failed:\n" + build.stderr)
            result = subprocess.run(
                ["vvp", str(output)], capture_output=True, text=True
            )
            if result.returncode:
                raise SystemExit(
                    "functional simulation failed:\n" + result.stdout + result.stderr
                )
            print(result.stdout.strip())
    return 0


if __name__ == "__main__":
    import sys

    if len(sys.argv) != 2:
        raise SystemExit("usage: check_submission.py candidate-dir")
    raise SystemExit(main(pathlib.Path(sys.argv[1])))
