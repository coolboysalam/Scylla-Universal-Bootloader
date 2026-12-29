# Read-only bench edition candidate
The default entry point still stops. The bench runtime exposes a separate start function, CDC poll function and optional read-only SD sector-zero test. It never writes internal flash, jumps to grblHAL, or authorizes raw ESP UART mode. The SD test must run before USB traffic and is not yet a USB command. It is not a distributable binary.

Required before enabling entry: verify physical actuator isolation, electrical USB supply/routing and VID/PID authorization, reset clock and interrupt vector. Use debugger-visible scylla_bench_status: 1 policy/initialization, 2 USB setup, 3 USB start completed. A successful status does not establish USB enumeration. The SD clock currently assumes an unused PLL2; subsequent calls may fail because PLL2 is already running.

Do not convert the existing NOT-FOR-FLASH ELF into a firmware image.
