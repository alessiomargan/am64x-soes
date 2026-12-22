# AM64x ICSSG1 SOES

Experimental SOES EtherCAT SubDevice port for the Texas Instruments AM64x EVM.
It runs on `MAIN_Cortex_R5_0_0` and uses ICSSG1 plus the TI EtherCAT SubDevice
firmware HAL as its ESC transport.

## Status

This is a work in progress, not a production-ready EtherCAT slave.

Currently validated:

- R5F application startup under FreeRTOS.
- ICSSG1 EtherCAT firmware and PDI event handling.
- SII EEPROM identity and mailbox information visible in TwinCAT.
- SM0 at `0x1000` and SM1 at `0x1400`, both 128 bytes.
- SOES mailbox validation reaches `ESC_checkmbx: OK`.

Still to validate completely:

- Stable INIT -> PREOP -> SAFEOP -> OP transitions.
- PDO exchange and application object behavior.
- Distributed clocks and SYNC0/SYNC1 handling.
- Persistence of EEPROM writes to the physical I2C EEPROM.

## Tested environment

- CCS Theia 21.0 (`/home/amargan/ti/ccs2100`)
- TI Arm Clang 4.0.4.LTS
- MCU+ SDK AM64x 12.00.00.27
- Industrial Communications SDK AM64x 2026.00.00.06
- SysConfig 1.26.0
- AM64x EVM, R5FSS0-0 and ICSSG1

## Repository layout

```text
.
|-- .project/.cproject/.ccsproject   Native CCS project metadata
|-- example.syscfg                   AM64x EVM peripheral configuration
|-- src/
|   |-- main.c                       FreeRTOS startup and SOES polling
|   `-- tiescsoc.c                   Board, PHY, PRU-ICSS and EEPROM setup
|-- external/
|   |-- SOES/                        SOES Git submodule
|   |   `-- soes/hal/advr_esc/
|   |       |-- esc_hw_am64x.c       AM64x ICSSG/FWHAL ESC adapter
|   |       `-- esc_hw_eep_am64x.c   SOES EEPROM backend
|   `-- uc-test/                     Test application and object dictionary
|-- targetConfigs/AM64x.ccxml        CCS target configuration
`-- load_dmsc_hsfs_local.js          Local CCS/DMSC initialization script
```

The reusable AM64x HAL lives in the SOES submodule. Board-specific AM64x EVM
initialization remains in this repository.

## Clone and initialize submodules

```sh
git clone --recurse-submodules <repository-url> r5fss0-0_am64x_soes
cd r5fss0-0_am64x_soes
```

For an existing checkout:

```sh
git submodule update --init --recursive
```

The submodules are:

- `external/SOES`: SOES stack and the AM64x ESC/EEPROM HAL.
- `external/uc-test`: object dictionary, hooks and application test support.

## Add and build the project in CCS Theia

1. Select **File > Add Folder to Workspace**.
2. Add `/home/amargan/work/code/firmware/r5fss0-0_am64x_soes`.
3. Select the `r5fss0-0_am64x_soes` project.
4. Build the `Debug` or `Release` configuration through CCS.

Do not import the old `.projectspec`. The repository already contains native
CCS `.project`, `.cproject` and `.ccsproject` metadata. Do not edit generated
files under `Debug/` or `Release/`.

The project links the MCU+ SDK FreeRTOS kernel and the appropriate variant of:

```text
ethercat_subdevice_icss_fwhal.am64x.r5f.ti-arm-clang.<configuration>.lib
```

## Load and run

The project does not create a boot image. Initialize the SoC using SBL NULL or
the CCS SoC initialization flow, then load:

```text
Debug/r5fss0-0_am64x_soes.out
```

Use `targetConfigs/AM64x.ccxml` and connect to `MAIN_Cortex_R5_0_0`. Do not run
Linux or another firmware image that owns ICSSG1 at the same time.

UART output is normally on `/dev/ttyUSB0` at 115200 8N1. Confirm the port name
after reconnecting the EVM because Linux enumeration can change.

## Runtime architecture

Startup follows this sequence:

1. `System_init()` and `Board_init()` initialize the R5F runtime.
2. FreeRTOS starts `freertos_main()`.
3. `Drivers_open()` and `Board_driversOpen()` open generated drivers.
4. `tiesc_socEvmInit()` configures the EVM and PHYs.
5. `bsp_init()` loads and starts the ICSSG EtherCAT firmware.
6. `bsp_start_esc_isr()` enables the PDI event path.
7. `PDItask()` waits for the ICSSG AL event and calls `PDI_Isr()`.
8. The application task calls `ecat_slv()` continuously.

SOES currently uses polling (`use_interrupt = 0`). The PDI task updates the
AL-event state; it must not run a second `ecat_slv()` worker in parallel.

## SII EEPROM handling

`tiescsoc.c` supplies the compiled `tiesc_eeprom[]` image as the FWHAL default
EEPROM image and configures the physical I2C EEPROM callbacks. TI FWHAL exposes
the active image through `eeprom_cache`.

SOES services ESC EEPROM requests through:

```text
ESC_eep_handler() -> EEP_process() -> EEP_read()/EEP_write()
```

`esc_hw_eep_am64x.c` maps the read and write operations to the FWHAL cache and
selects a four- or eight-byte read size from the ESC EEPROM control register.
Cache writes are not currently guaranteed to be committed to physical EEPROM.

The SII mailbox description must match
`external/uc-test/common_src/soes_test/include/ecat_options.h`:

| SyncManager | Address | Size | Direction |
| --- | ---: | ---: | --- |
| SM0 | `0x1000` | 128 bytes | Master to slave |
| SM1 | `0x1400` | 128 bytes | Slave to master |

## Expected diagnostics

```text
AM64x ICSSG1 SOES FREERTOS application
soes: Slave stack init started
soes: AL event mask = 0x00000331
soes: ESC_checkmbx soes: OK
```

The `0x00000331` mask enables AL Control, SyncManager change, EEPROM, SM0 and
SM1 events. Repeated `ESC_checkmbx: OK` means the mailbox setup is valid, but
the master may still be retrying INIT -> PREOP. Inspect these ESC registers:

- AL Control: `0x0120`
- AL Status: `0x0130`
- AL Status Code: `0x0134`
- AL Event Request: `0x0220`

For PREOP, AL Control and AL Status should both be `0x0002`, with AL Status Code
equal to zero.

## License

This repository combines application code with TI SDK components and external
Git submodules. Refer to the license files in each component and submodule.
