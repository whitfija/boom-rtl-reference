# Vulnerability Analysis

Each subfolder documents one potential vulnerability in the SonicBOOM core
(`SmallBoomV3Config`), traced to the readable Chisel source and the generated
SystemVerilog in `../rtl/`.

All four target the branch predictor unit (BPU) in BOOM's front-end
(`generators/boom/src/main/scala/v3/ifu/bpd/`).
Each one reads or poisons state in one specific predictor module in BOOM's
`branchPredictor` composition chain (see `../PROVENANCE.txt` for the pinned
commit this is all traced against).

Source for all four attacks: Rutvik Chavda, *"Side-Channel Attacks in RISC-V
BOOM Front-End,"* M.S. Thesis, Virginia Tech, 2023.

## Index

| # | Vulnerability | Target structure | Config used |
|---|---|---|---|
| 1 | [BRAD-v1](./1-brad-v1) - BRAnch Direction | BIM table + BTB, backed by the 1-level predictor (NLP) | `SmallBoomV3NLPOnlyConfig` (succeeds) vs. plain `SmallBoomV3Config` (fails under TAGE) |
| 2 | [BRAD-v2](./2-brad-v2) - BRAnch Direction | Same BIM-table channel as BRAD-v1, backed by TAGE instead of NLP | `SmallBoomV3TAGENoLoopConfig` / plain `SmallBoomV3Config` |
| 3 | [PINK](./3-pink) - Pointer-based INdirect jump with Known targets | BTB only, via a mispredicted indirect call | plain `SmallBoomV3Config` (no custom mixin needed) |
| 4 | [PLoop](./4-ploop) - Predictive Loop | Loop predictor (paired with TAGE) | `SmallBoomV3LoopOnlyConfig` / plain `SmallBoomV3Config` |

## Status

| # | Result (Verilator, n=500) |
|---|---|
| 1 BRAD-v1 | NLP-only: 65 vs 77 cycles (channel). Default: 65 vs 64 (none). As predicted. |
| 2 BRAD-v2 | Default: no channel (65 vs 64, independent of training rounds 8/16/32). TAGENoLoop: ~11-14 cycle gap but matched is slower (inverted sign). Differs from prediction; not yet explained. |
| 3 PINK | 85 vs 96 cycles, ~11-cycle gap. |
| 4 PLoop | Not yet run. |

Chavda reports BRAD-v1/v2 and PLoop are unreliable on Verilator; treat these
as simulator results, not FPGA-validated.

## Configs

Three custom Chipyard config mixins isolate individual predictor modules by
overriding `BoomCoreParams.branchPredictor`, so each attack can be tested
against a BPU with only the module(s) it targets present.

- `SmallBoomV3NLPOnlyConfig` - BIM + BTB only, no TAGE, no loop predictor.
- `SmallBoomV3TAGENoLoopConfig` - the default chain minus the loop predictor (ubtb → bim → btb → tage).
- `SmallBoomV3LoopOnlyConfig` - BIM + BTB + loop predictor, no TAGE.

Mixin source lives in `generators/boom/src/main/scala/v3/common/config-mixins.scala`
(appended after `WithSWBPD`); the three top-level config classes are appended
to `generators/chipyard/src/main/scala/config/BoomConfigs.scala`.
