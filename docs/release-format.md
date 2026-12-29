# Stable firmware release contract

Experimental ELF artifacts must never be published as installable firmware. A validated grblHAL release requires `scylla-grblhal.bin` and `scylla-grblhal.json` in a stable GitHub Release tagged `vX.Y.Z`. The JSON contains schema=1, component=grblHAL, board="BTT Scylla V1.0", mcu="STM32H723VGT6", profile="voron-cascade-scylla-v1", base=134348800 (0x08020000), version matching the tag, asset="scylla-grblhal.bin", and lowercase sha256 of the binary. GitHub must report SHA256 digests for both assets. Validate the actual build profile and hardware before publication. CRC and SHA256 checks are integrity checks, not independent code signing.

Check: `python tools/scylla_release.py --current 0.1.0`

Download and prepare a new directory: `python tools/scylla_release.py --current 0.1.0 --download SD_Update`

The current version is manually supplied. No direct flashing or automatic hardware installation is supported. Bootloader, ESP32 and updater self-update require separate release contracts.
