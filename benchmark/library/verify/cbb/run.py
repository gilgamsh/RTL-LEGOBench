#!/usr/bin/env python3
"""Verify promoted CBB source hashes and run the original public RTL regressions.

Works inside an agent library copy; no candidate tree or hidden evaluator needed.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
LIBRARY = HERE.parents[1]


def checked(command, cwd):
    result = subprocess.run(command, cwd=cwd, capture_output=True, text=True, timeout=90)
    if result.returncode:
        raise RuntimeError(f"{command[0]} failed:\n{result.stdout}{result.stderr}")
    return result.stdout + result.stderr


def run(component, work):
    name = component["id"]
    top = component.get("top", "tb_" + name)
    rtl = [str(LIBRARY / path) for path in component["rtl"]]
    tb = str(HERE / component["testbench"])
    upstream = component.get("upstream_regression", False)
    includes = ["-I" + str(HERE / "tests/support"),
                "-I" + str(LIBRARY / "rtl/tinycbb/func")]
    output = str(work / (name + ".vvp"))
    checked(["iverilog", "-g2012", "-Wall", *includes,
             *(["-DU_DLY=#0.1"] if upstream else []),
             "-s", top, "-o", output, *rtl, tb], work)
    text = checked(["vvp", *(["-n"] if upstream else []), output], work)
    if (component.get("pass_marker", "PASS: " + name) not in text or
            re.search(r"(?mi)^ERROR:", text)):
        raise RuntimeError(f"{name}: functional regression failed:\n{text}")
    checked(["verilator", "--lint-only", "--timing", "-Wno-fatal", "-Wall",
             *includes, "--top-module",
             component.get("lint_top", component["modules"][0] if upstream else top),
             *rtl, *([] if upstream else [tb])], work)
    return f"PASS: {name} (Icarus function, Verilator lint)"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("components", nargs="*", help="component IDs; default: all")
    parser.add_argument("--systemc", action="store_true", help="also compile/run every selected per-module M_A/M_P and RTL comparison")
    args = parser.parse_args()
    record = json.loads((HERE / "promotion.json").read_text())
    for row in record["files"]:
        path = (LIBRARY / row["library_path"]).resolve()
        if not path.is_relative_to(LIBRARY) or hashlib.sha256(path.read_bytes()).hexdigest() != row.get("library_sha256", row["sha256"]):
            raise ValueError(f"promoted source hash mismatch: {row['library_path']}")
    components = {item["id"]: item for item in record["components"]}
    unknown = set(args.components) - components.keys()
    if unknown:
        parser.error(f"unknown components: {sorted(unknown)}")
    selected = [components[name] for name in args.components] if args.components else list(components.values())
    pairs = []
    for component in selected:
        for name in component["modules"]:
            pair = LIBRARY / "sc/pairs" / name
            contract = json.loads((LIBRARY / "contracts" / (name + ".json")).read_text())
            metadata = json.loads((pair / "pair.json").read_text())
            if (contract.get("module") != name or metadata.get("module") != name or
                    metadata.get("status") != "verified"):
                raise ValueError(f"incomplete promoted pair/contract: {name}")
            for filename in (f"{name}_arch.h", f"{name}_cycle.h", f"{name}_params.h",
                             f"tb_{name}_cycle.cpp", f"tb_{name}_cosim.sv"):
                if not (pair / filename).is_file():
                    raise ValueError(f"missing promoted companion file: {name}/{filename}")
            pairs.append(pair)
    with tempfile.TemporaryDirectory(prefix="hicb-frozen-cbb-") as temp:
        with ThreadPoolExecutor(max_workers=4) as pool:
            for message in pool.map(lambda item: run(item, Path(temp)), selected):
                print(message, flush=True)
    print(f"PASS: {len(selected)} promoted RTL regressions; {len(record['files'])} source hashes")
    if args.systemc:
        def check_pair(pair):
            with tempfile.TemporaryDirectory(prefix="hicb-pair-") as work:
                checked(["bash", str(LIBRARY / "sc/run_pair.sh"), str(pair), work], HERE)
            return f"PASS: {pair.name} (M_A/M_P and RTL cosimulation)"
        with ThreadPoolExecutor(max_workers=4) as pool:
            for message in pool.map(check_pair, pairs):
                print(message, flush=True)
        print(f"PASS: {len(pairs)} promoted SystemC pairs")


if __name__ == "__main__":
    main()
