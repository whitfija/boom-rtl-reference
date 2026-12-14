# PLoop - Predictive Loop (loop predictor, paired with TAGE)

Target: BOOM's loop predictor, specifically the trip-count confidence
counter it uses to anticipate when a loop-closing branch will exit.

## Config

Plain `SmallBoomV3Config` (default chain, includes TAGE + loop predictor)
and `SmallBoomV3LoopOnlyConfig` (BIM + BTB + loop predictor, no TAGE -- see
`WithLoopOnlyBPD.scala` in this folder).

## Build

```
riscv64-unknown-elf-gcc -O0 -std=gnu99 -fno-common -fno-builtin-printf
-march=rv64imafd -mabi=lp64d -mcmodel=medany
-specs=htif_nano.specs
-static -T ~/chipyard/tests/htif.ld -Wl,--wrap=atexit
ploop.c ~/chipyard/tests/atexit-workaround.c -o ploop.riscv
```

## Run

```
cd ~/chipyard/sims/verilator
make CONFIG=SmallBoomV3Config         run-binary BINARY=/path/to/ploop.riscv   # expect: SUCCEEDS
make CONFIG=SmallBoomV3LoopOnlyConfig run-binary BINARY=/path/to/ploop.riscv   # expect: SUCCEEDS
```

## Result

Not yet run.

## Design note: trip-count confound (fixed before running)

An earlier draft had the spy probe at a different trip count for the
matched and mismatched cases, so the spy executed a different number of real
iterations in each and raw cycle totals would have mixed extra work with the
misprediction penalty. In the current `ploop.c` the spy **always** probes
`TRAIN_TRIP_COUNT` (10); only the victim's trained trip count toggles between
10 and `GUESS_TRIP_COUNT` (6). The spy's work is therefore identical every
round and only predictor state differs. Disassembly of `shared_loop` confirms
a real runtime-bounded loop with a backward `blt` (not unrolled or folded).

## What `ploop.c` is testing

`shared_loop(trip_count)` holds one static loop-closing conditional branch,
iterating a fixed trivial body `trip_count` times. Both victim and spy call
through this same site, so they share one loop-predictor entry for it.

- **Victim** (`victim_train`) calls `shared_loop(trained_trip)`
  `TRAIN_ROUNDS` (7) times in a row -- consecutive matching rounds needed to
  saturate the loop predictor's confidence counter, analogous to BRAD's
  2-bit-counter warmup but learning a trip *count* instead of a direction
  *bit*.
- **Spy** (`spy_probe`) always calls `shared_loop(TRAIN_TRIP_COUNT)`, timed
  with `rdcycle()` immediately before and after (see the design note above). If
  the victim just trained toward `TRAIN_TRIP_COUNT`, the predictor expects
  exit at the same count the spy actually runs (fast, correctly predicted);
  if the victim trained toward `GUESS_TRIP_COUNT` instead, the predictor
  expects exit after 6 iterations and is wrong about the spy's 10 (slow,
  mispredicted).
- `main()` alternates which trip count the victim trains toward across
  rounds (repeated ~1000 times) and separately averages the cycle count for
  matched vs. mismatched rounds.

A real attacker wouldn't know which trip count the victim actually trained
toward; `guess_is_correct` is used here only to label the result for
validation.
