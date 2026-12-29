# Development status — 2026-12-30
**Development candidate, not an installable release.** This report distinguishes actual CI results from hardware validation.

## Verified software milestones
- Build [146](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52636424087): independent inert CI BIN/HEX build and structural validation passed.
- Build [150](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52636877349): backup inspection tests passed.
- Build [152](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52638052016): USB supply configuration compiled and linked.
- Earlier Windows updater build [8](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52634537572): EXE packaging and mocked ESP backup/restore passed.
- New INFO probe, regression tests and Windows GUI integration are committed; their latest CI outcome is not yet verified.

## Memory contract
The upstream [Scylla bootloader profile](https://github.com/dresco/STM32H7xx/blob/master/platformio.ini) uses STM32H723VGTX_BL_FLASH.ld. [Linker source](https://github.com/dresco/STM32H7xx/blob/master/STM32H723VGTX_BL_FLASH.ld), observed blob 692bd62783abd9ac8e2296bb80e1316d10168842, confirms:
- boot 0x08000000–0x0801FFFF, 128 KiB;
- application 0x08020000–0x080DFFFF, 768 KiB, less 32-byte project manifest (maximum 786400 bytes);
- NVS 0x080E0000–0x080FFFFF, 128 KiB.
Upstream Src/flash.c stores emulated EEPROM in the final sector. Verify the exact deployed grblHAL binary, its relocation and settings configuration before migration. Standard non-bootloader binaries must not be used.

## Capability matrix
| Capability | Evidence |
|---|---|
| Boot policy, manifest, CRC, bounded update manager | Host regression pass |
| SDMMC, FatFS, PLL2R | Compiled/linked; no physical SD test |
| STM32 USB flashing | Incomplete; staging and destructive runtime connection not implemented |
| SD update | Streaming code tested with mocks; hardware integration incomplete |
| USB CDC INFO | Firmware linked; new host probe and GUI committed; no enumeration test |
| ESP32 UART bridge | Linked; disabled by default; ROM entry unresolved |
| ESP32 backup/restore | Mock tests pass, direct UART CLI only; no physical verification |
| GitHub firmware retrieval | Mock tests pass; no actual compatible release published |
| Windows updater | Previous EXE build passed; latest GUI build pending |
| Active Bench BIN/HEX | Build script exists; no authorized identity or active artifact |
| Production bootloader | Not released |

## Hardware gates
Schematic review: see [scylla-v1-schematic-review.md](scylla-v1-schematic-review.md). USB PHY candidate uses HSI48, PA11/PA12, LQFP100 supply configuration; confirm actual rail voltage, JP3, current budget and USB identity. ESP32 RT/EN and GPIO2 strap require physical verification. Verify safe motor-enable and relay levels, isolate motor and VFD power. Do not treat software flags as physical interlocks.

1. Read two full STM32 dumps via existing ROM DFU, compare with tools/inspect_backup.py; save option-byte information separately without changing it.
2. Confirm authorized VID/PID and actual electrical conditions. Only then use scripts/build-bench.sh with explicit bench attestation. Do not flash inert CI artifacts.
3. On isolated hardware test USB enumeration and INFO (tools/scylla_probe.py), SD read, reset and recovery.
4. Complete and validate flash ECC handling, same-bank programming, staging and explicit update authorization. Verify grblHAL NVS preservation and handoff.
5. Verify ESP ROM boot entry and physical readback before integrating backup/restore in GUI.
No physical access, backup, flash installation, or production release was performed in this development session. No option bytes were changed.

Author/project: Omid Taheri / Voron Cascade community project.

## USB transfer dry-run update
Builds 156 and 159 passed; Windows updater build [16](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52638435157) passed. Added transfer_check.c and connected framed BEGIN/WRITE/STATUS/VERIFY/ABORT to CDC. CRC is incremental; bytes are discarded, not staged. COMMIT always rejected. New maximum-image, duplicate-chunk and corruption regression tests added; latest CI not yet verified. No flash write or board test. Persistent staging and destructive update integration remain incomplete.

## Production integration: staged commit
Build 187 passed for SD-backed USB staging. The USB COMMIT dispatcher now supports an explicit board-supplied authorization callback and flash operations table, defaulting to rejection if absent. Added simulated six-sector install, unauthorized rejection and duplicate-commit tests. The production board policy does not yet register hardware flash operations; latest tests not yet verified. ECC recovery, physical interlock, active startup, ESP ROM entry and hardware validation remain open. No v1.0.0 release.

## Guarded application launch and ECC handling
Build [195](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52640548371) passed for gated COMMIT and simulated flash installation. Added a narrow precise HardFault recovery path for guarded application reads, validated against CMSIS H723 register definitions. Only exact guarded load PC, expected address, precise bus fault and ECC double-error status qualify; other faults halt. The committed manifest, application CRC and vector reads now use guarded access before handoff in the integration build. This is not hardware-verified ECC recovery, does not cover faults during flash programming, and does not activate a production entry. No physical fault injection performed. New build pending. Reference: ST RM0468 and AN5342.

## Production entry integration
Added production_entry.c/.h and recovery_runtime.h; the integrated build now links the production startup rather than the old inert integration entry. It requests a board policy and optional flash operations before invoking guarded application launch/recovery. The weak default board policy intentionally denies execution. An actual board policy, electrical validation, USB identity, flash write fault handling and ESP ROM entry are still missing. No active production firmware or v1.0.0 release has been generated. Latest build pending verification.
