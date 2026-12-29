# Scylla V1.0 bench validation gates
This repository still builds a link-only prototype. Do not flash its ELF. No machine power may be connected during initial bench tests; isolate the 48 V motor supply and VFD mains physically, not through firmware.

Before creating a runnable bench image:
- Verify schematic and actual levels of all motor enable outputs (including PC2_C versus PC2), relay PD5 and spindle-related outputs. Measure reset states and external pull resistors. Do not guess polarity.
- Confirm USB PA11/PA12 routing, VDD33USB/VDD50USB topology and VBUS detection policy. Supply an authorized, nonzero VID/PID.
- Verify HSI48 and USB SOF clock recovery, SysTick and OTG HS interrupt vector entries against the exact CMSIS device header.
- Confirm SDMMC kernel PLL source and stable card supply.
- Verify ESP GPIO0 and PE10 electrical connection to module EN/RT. Leave PE10 untouched until verified.
- Verify actual grblHAL linker origin, vector relocation, stack regions and NVS reservation. Preserve a full backup using ROM DFU or SWD where permitted.
- Address flash ECC faults on erased or interrupted manifest reads, same-bank flash stalls, and watchdog/timebase behavior before destructive update.
- Enable USB INFO first on isolated board, then SD read, then flash writes, then ESP bridge; confirm reset/recovery after each stage.

The startup policy defaults to STOP. Software policy flags do not prove physical isolation. Do not enable automatic application launch or actuator outputs in a bench image.
