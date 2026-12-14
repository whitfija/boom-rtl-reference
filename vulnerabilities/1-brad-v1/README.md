# BRAD-v1 - BRAnch Direction (BIM, NLP-backed)

Target: the 2-bit saturating counter in BOOM's BIM (Bi-Modal) table, which
predicts the direction (taken / not-taken) of a conditional branch.

## Config

`SmallBoomV3NLPOnlyConfig` (BIM + BTB only, no TAGE, no loop predictor --
see `WithNLPOnlyBPD.scala` in this folder) vs. plain `SmallBoomV3Config`
(default chain: ubtb → bim → btb → tage → loop).

## Build

```
riscv64-unknown-elf-gcc -O0 -std=gnu99 -fno-common -fno-builtin-printf
-march=rv64imafd -mabi=lp64d -mcmodel=medany
-specs=htif_nano.specs
-static -T ~/chipyard/tests/htif.ld -Wl,--wrap=atexit
brad_v1.c ~/chipyard/tests/atexit-workaround.c -o brad_v1.riscv
```

## Run

```
cd ~/chipyard/sims/verilator
make CONFIG=SmallBoomV3NLPOnlyConfig run-binary BINARY=/path/to/brad_v1.riscv   # expect: SUCCEEDS
make CONFIG=SmallBoomV3Config        run-binary BINARY=/path/to/brad_v1.riscv   # expect: FAILS (TAGE wins)
```

## Result

Not yet run. 

## What `brad_v1.c` is testing

`shared_branch(taken)` holds one static conditional branch: `if (taken) ...
else ...`, with both sides doing the same amount of visible work (a single
add, different constant) so neither side is architecturally cheaper than
the other. Both victim and spy call through this same site, so they share
one BIM counter for it.

- **Victim** (`victim_train`) calls `shared_branch(secret_dir)` `TRAIN_ROUNDS`
  (2) times in a row -- enough consecutive matching calls to saturate the
  2-bit counter into a stable strong state. One call only nudges the
  counter a single step, which may not be enough to change its predicted
  direction yet.
- **Spy** (`spy_probe`) calls `shared_branch(guess)` once, timed with
  `rdcycle()` immediately before and after. If `guess` matches the
  direction the BIM counter is currently saturated toward, the branch
  predicts correctly (fast); if not, the core mispredicts and pays a
  pipeline-flush penalty (slow).
- `main()` alternates guesses across rounds (train → probe, repeated
  ~1000 times) and separately averages the cycle count for matched vs.
  mismatched rounds.

A real attacker wouldn't know `secret_dir`; it's fixed here only so the
spy's inferred guess can be checked against ground truth.
