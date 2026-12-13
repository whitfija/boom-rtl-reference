# SonicBOOM (SmallBoomV3Config) Generated RTL

This repository contains the SystemVerilog generated for the SonicBOOM
out-of-order RISC-V core (BOOM v3, `SmallBoomV3Config`) using Chipyard. It is
provided as a stable reference for a hardware security analysis course project,
so that specific modules and lines can be cited and linked.

The RTL was not written by hand. Chipyard elaborates the Chisel source
(`generators/boom`) into FIRRTL, and firtool (CIRCT) lowers it to
SystemVerilog. Module and signal names are therefore auto-generated; see
`PROVENANCE.txt` for the exact Chipyard and BOOM commits and tool versions
needed to regenerate it.

## Purpose
For demo, presentation, and report for final project in EE I4410 Advanced Computer Architecture,  a course at the City College of New York, Fall 2026.

## Contents
- `rtl/`: generated SystemVerilog for the chip (files listed in `*.top.f`)
- `*.top.f`: filelist of the chip's source files
- `top_module_hierarchy.json`: module hierarchy
- `*.dts`: device tree for this configuration
- `PROVENANCE.txt`: commits, config, build command, tool versions
- `LICENSE-*`: upstream licenses (BOOM and Chipyard are BSD-3-Clause; some included Rocket Chip components are Apache-2.0)

## Upstream
- Chipyard: https://github.com/ucb-bar/chipyard
- SonicBOOM: https://github.com/riscv-boom/riscv-boom
