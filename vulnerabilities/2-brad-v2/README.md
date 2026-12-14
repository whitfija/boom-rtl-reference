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
make CONFIG=SmallBoomV3Config           run-binary BINARY=/path/to/brad_v2.riscv   # expected SUCCEEDS; observed: no channel
make CONFIG=SmallBoomV3TAGENoLoopConfig run-binary BINARY=/path/to/brad_v2.riscv   # expected SUCCEEDS; observed: gap, inverted sign

# Each run overwrites output/<config>/brad_v2.log - copy it out right away.
```

## Result (n=500 probes per category, Verilator)

| Config | `TRAIN_ROUNDS_V2` | `secret_dir` | MATCHED avg | MISMATCHED avg | Log |
|---|---|---|---|---|---|
| `SmallBoomV3Config` | 8 | 1 | 65 | 64 | `brad_v2_default_8rounds.txt` |
| `SmallBoomV3Config` | 16 | 1 | 65 | 64 | not saved |
| `SmallBoomV3Config` | 32 | 1 | 65 | 64 | `brad_v2_default_32rounds.txt` |
| `SmallBoomV3Config` | 32 | 0 | 64 | 65 | `brad_v2_default_secret0.txt` |
| `SmallBoomV3TAGENoLoopConfig` | 32 | 1 | 78 | 64 | not saved (overwritten) |
| `SmallBoomV3TAGENoLoopConfig` | 32 | 0 | 76 | 65 | `brad_v2_tagenoloop_secret0.txt` |

Observations:

- **Plain `SmallBoomV3Config` shows no channel.** MATCHED and MISMATCHED
  are within 1 cycle at both secret values, and the 8/16/32-round results
  are identical, so training depth is not what limits the attack. This
  differs from the original expectation (Chavda Table 9.1) that BRAD-v2
  succeeds under the default TAGE config.
- **`SmallBoomV3TAGENoLoopConfig` shows a ~11-14 cycle gap that follows the
  secret.** It appears at both `secret_dir` values, so it is not a fixed
  per-direction timing bias.
- **The sign is inverted relative to BRAD-v1:** here MATCHED is the *slow*
  case and MISMATCHED sits at the ~64-65 cycle baseline.
- The committed `brad_v2.c` uses `TRAIN_ROUNDS_V2=32` and `secret_dir=0`
  (the final configuration used for the saved logs).

Not yet explained. Candidate explanations, none tested: (1) the spy's guess
alternates by `round % 2`, a fully deterministic pattern that TAGE/loop
history may learn independent of the secret (testable by randomizing the
guess sequence); (2) an interaction between spy and victim under TAGE's
history-based indexing producing the sign inversion; (3) Verilator timing
inaccuracy, which Chavda reports for BRAD-v1/v2. These are open questions,
not confirmed mechanisms.

## What `brad_v2.c` is testing

Identical code shape to `brad_v1.c` (`shared_branch(taken)`, same symmetric
branch bodies, same noinline discipline) -- see that file's README for the
full mechanism writeup. The only load-bearing differences are:

- `TRAIN_ROUNDS_V2` instead of `TRAIN_ROUNDS` (more consecutive training
  calls, intended to hold the BIM counter stable against TAGE's
  interference; in practice 8, 16 and 32 gave identical results under the
  default config - see Result).
- the config(s) it's run against (TAGE present instead of NLP-only).

A real attacker wouldn't know `secret_dir`; it's fixed here only so the
spy's inferred guess can be checked against ground truth.
