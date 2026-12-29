# Scylla Universal Bootloader
Universal STM32H723 and ESP32 Bootloader for BIGTREETECH Scylla V1.0

**Development only — do not flash.**

## Proposed flash layout
- Bootloader: 0x08000000–0x0801FFFF
- Application: 0x08020000–0x080DFFFF
- Settings reservation: 0x080E0000–0x080FFFFF (verify exact grblHAL build before erase).

## Milestones
- [ ] Verify GPIO polarity and ESP32 boot straps on hardware.
- [ ] Implement safe GPIO initialization and application handoff.
- [ ] Implement USB CDC ESP32 bridge and recovery mode.
- [ ] Implement bounded STM32 update and integrity validation.
- [ ] Test with motors and spindle power physically disconnected.

Factory ROM DFU remains the recovery path. No option bytes should be changed during initial development.

Initial CI validates dependency checkout and compilation of the memory contract only; it does not produce installable firmware.
