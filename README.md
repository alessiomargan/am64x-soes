# AM64x ICSSG1 SOES no-RTOS

This repository contains the CCS project `r5fss0-0_nortos_soes` for the
AM64x EVM. It runs SOES on `MAIN_Cortex_R5_0_0` and uses ICSSG1 as the
EtherCAT ESC.

## Submodules

```sh
git submodule update --init --recursive
```

- `external/SOES`: SOES stack and object dictionary sources.
- `external/uc-test`: shared object dictionary and application test sources used
  by the F28/F29 projects. The first AM64x milestone uses SOES's small TIESC
  object dictionary; uc-test integration is kept as the next application-layer
  step after the no-RTOS ICSSG transport is validated.

## HAL ownership

The reusable SOES hardware adapter is in the SOES submodule at
`external/SOES/soes/hal/advr_esc`:

- `esc_hw_am64x.c`: SOES `ESC_read`, `ESC_write`, event-mask and PDI callbacks
  implemented with the current `tiescbsp.h` APIs.
- The existing `external/SOES/soes/hal/tiesc/esc_hw.h` is reused unchanged;
  no AM64x-specific public header is currently required.

The following remain board/application files, because they configure AM64x EVM
resources rather than the SOES ESC API:

- TI `tiescsoc.c` and `tiescsoc.h`: ICSSG1, PHY, timesync router, EEPROM and
  board-specific setup.
- `example.syscfg`: pinmux, ICSSG1, PHY, UART, EEPROM and linker layout.
- `src/main.c`: no-RTOS lifecycle and polling loop.

The project builds `external/SOES/soes/hal/advr_esc/esc_hw_am64x.c`, not the
legacy SOES
`hal/tiesc/esc_hw.c`. The AM64x adapter accounts for the current FWHAL read and
write indication signatures and leaves EEPROM servicing with ICSSG FWHAL.

## Add the project folder and build

In CCS Theia, use **File > Add Folder to Workspace** and select this repository:

```text
/home/amargan/work/code/firmware/am64x-soes
```

The repository contains the native CCS `.project`, `.cproject` and
`.ccsproject` metadata, so importing the `.projectspec` is not required.
Build the `Debug` or `Release` configuration through CCS. The project
deliberately has no boot-image post-build step; load the generated `.out`
after SBL NULL or CCS SoC initialization.

Validated with CCS 21.0, TI Arm Clang 4.0.4.LTS, MCU+ SDK 12.00.00.27,
Industrial Communications SDK 2026.00.00.06 and SysConfig 1.26.0. Clean Debug
and Release builds both complete with zero errors and zero warnings.

UART output is on `/dev/ttyUSB0`, 115200 8N1.
