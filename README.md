# Scylla Universal Bootloader
Experimental recovery firmware and Windows updater for BIGTREETECH Scylla V1.0 / STM32H723VG / ESP32, developed for Voron Cascade.

**Development only — no installable release. Do not flash CI artifacts.**

[English development report](docs/STATUS.en.md) | [گزارش کامل فارسی](docs/STATUS.fa.md) | [Build results](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions)

## Current status / وضعیت فعلی
Host regression tests and independent inert BIN/HEX validation have passed; USB/SD/ESP hardware operation remains unverified. The Windows updater supports offline SD package preparation and GitHub release checks; a read-only USB INFO probe was added in source.

تست نرم‌افزاری و ساخت خروجی غیرفعال CI موفق بوده است. بوت‌لودر عملیاتی هنوز منتشر نشده و تست روی برد واقعی باقی مانده است.

## Memory layout
| Region | Address | Size |
|---|---|---|
| Boot | 0x08000000 | 128 KiB |
| Application | 0x08020000 | 768 KiB minus 32-byte manifest |
| NVS | 0x080E0000 | 128 KiB |

Matches the upstream grblHAL H723VG bootloader linker; exact deployed firmware compatibility must be verified.

## Documentation
- [Schematic review](docs/scylla-v1-schematic-review.md)
- [DFU backup](docs/dfu-backup.md)
- [Bench validation](docs/bench-validation.md)
- [Bench edition](docs/bench-edition.md)
- [Release format](docs/release-format.md)

Factory ROM DFU remains the recovery path. Do not change option bytes, disable read protection, or connect actuator power for initial bench testing.
