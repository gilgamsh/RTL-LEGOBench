# DES_0005 public smoke

Run `./run.sh <candidate-dir>` from this directory. The smoke checks the
declared top-level parameters, asynchronous reset, one EDE known vector, and
the required 48 rising-edge output latency. It is intentionally smaller than
the private evaluator and contains no reference model or hidden vectors.
