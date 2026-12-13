#!/usr/bin/env bash
set -eu
python3 "$(dirname "$0")/check_submission.py" "${1:?usage: run.sh candidate-dir}"
