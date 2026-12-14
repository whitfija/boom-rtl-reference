# PINK - Pointer-based INdirect jump with Known targets

Target: BOOM's BTB, via a mispredicted indirect jump/call.

## Config

No custom predictor mixin needed, tested against plain
`SmallBoomV3Config` (default predictor chain: ubtb → bim → btb → tage → loop).

## Build

```
riscv64-unknown-elf-gcc -O0 -std=gnu99 -fno-common -fno-builtin-printf
-march=rv64imafd -mabi=lp64d -mcmodel=medany
-specs=htif_nano.specs
-static -T ~/chipyard/tests/htif.ld -Wl,--wrap=atexit
pink.c ~/chipyard/tests/atexit-workaround.c -o pink.riscv
```

## Run

```
cd ~/chipyard/sims/verilator
make CONFIG=SmallBoomV3Config run-binary BINARY=/path/to/pink.riscv
```

## Result (confirmed, n=500)

MATCHED avg=85 cycles, MISMATCHED avg=96 cycles - stable ~11-cycle gap, sign-checked
against secret_bit=0.

## What `pink.c` is testing

`indir_jump(val)` holds one static indirect call site: a function pointer that
resolves to one of two functions, `t1_fn` or `t2_fn`, depending on `val`. Both
victim and spy call through this same site, so they share one BTB entry for
it. The BTB's job is to predict, ahead of resolving the pointer, which of the
two targets will be taken.

- **Victim** (`victim_train`) always calls `indir_jump(secret_bit)`, i.e. it
  always jumps toward whichever function the secret selects. This is the one
  action that sets the BTB's "last target" state for this call site.
- **Spy** (`spy_probe`) calls `indir_jump(guess)` with a known guess, timed
  with `rdcycle()` immediately before and after. If `guess` matches what the
  victim just trained the BTB toward, the BTB predicts correctly and the call
  resolves fast; if it doesn't match, the core predicts the wrong target and
  pays a pipeline-redirect penalty, so the call is measurably slower.
- `main()` alternates guesses across rounds (train → probe, repeated 100–500
  times), and separately averages the cycle count for rounds where the guess
  matched the secret vs. rounds where it didn't.

No training *loop* is needed (unlike BRAD-v1/v2) because the BTB's indirect-
target slot just remembers the single last target taken from that call site.
There's no multi-bit saturating counter to warm up first. That's also why
Chavda's thesis reports PINK working under every predictor combination that
includes a BTB, regardless of which backing predictor (NLP/TAGE/etc.) is
present: PINK never touches that backing predictor at all.

A real attacker wouldn't know `secret_bit`.
