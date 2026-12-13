# i2c_0007 public smoke

Run `./run.sh <candidate-dir>` from this directory. The smoke checks the
dual-clock interface, independent reset flags, synchronized visibility of a
write, FIFO ordering, full/empty behavior, and registered data stability on a
read while empty. It does not expose the private harness or reference model.
