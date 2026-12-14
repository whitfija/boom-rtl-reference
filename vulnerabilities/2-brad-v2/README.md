# BRAD-v2 - BRAnch Direction (BIM, TAGE-backed)

Target: the same BIM 2-bit saturating-counter direction channel as BRAD-v1,
but tested with TAGE (instead of the 1-level predictor) as the backing
predictor.

## Config

Plain `SmallBoomV3Config` (default chain, includes TAGE) and
`SmallBoomV3TAGENoLoopConfig` (default minus the loop predictor -- TAGE
still present; see `WithTAGENoLoopBPD.scala` in this folder).
## Build

```
riscv64-unknown-elf-gcc -O0 -std=gnu99 -fno-common -fno-builtin-printf
-march=rv64imafd -mabi=lp64d -mcmodel=medany
-specs=htif_nano.specs
-static -T ~/chipyard/tests/htif.ld -Wl,--wrap=atexit
brad_v2.c ~/chipyard/tests/atexit-workaround.c -o brad_v2.riscv
```

## Run

```
cd ~/chipyard/sims/verilator
make CONFIG=SmallBoomV3Config           run-binary BINARY=/path/to/brad_v2.riscv   # expect: SUCCEEDS
make CONFIG=SmallBoomV3TAGENoLoopConfig run-binary BINARY=/path/to/brad_v2.riscv   # expect: SUCCEEDS
```

## Result

Not yet run. 

## What `brad_v2.c` is testing

Identical code shape to `brad_v1.c` (`shared_branch(taken)`, same symmetric
branch bodies, same noinline discipline) -- see that file's README for the
full mechanism writeup. The only load-bearing differences are:

- `TRAIN_ROUNDS_V2` instead of `TRAIN_ROUNDS` (more consecutive training
  calls, to hold the BIM counter stable against TAGE's interference).
- the config(s) it's run against (TAGE present instead of NLP-only).

A real attacker wouldn't know `secret_dir`; it's fixed here only so the
spy's inferred guess can be checked against ground truth.
