# PINK - Pointer-based INdirect jump with Known targets

Target: BOOM's BTB, via a mispredicted indirect jump/call.

## Config

No custom predictor mixin needed, tested against plain
`SmallBoomV3Config` (default predictor chain: ubtb → bim → btb → tage → loop).

## Build

'''
riscv64-unknown-elf-gcc -O0 -std=gnu99 -fno-common -fno-builtin-printf
-march=rv64imafd -mabi=lp64d -mcmodel=medany
-specs=htif_nano.specs
-static -T ~/chipyard/tests/htif.ld -Wl,--wrap=atexit
pink.c ~/chipyard/tests/atexit-workaround.c -o pink.riscv
'''

## Run

'''
cd ~/chipyard/sims/verilator
make CONFIG=SmallBoomV3Config run-binary BINARY=/path/to/pink.riscv
'''

## Result (confirmed, n=500)

MATCHED avg=85 cycles, MISMATCHED avg=96 cycles - stable ~11-cycle gap, sign-checked
against secret_bit=0.
