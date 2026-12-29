# Scylla V1.0 schematic review
Source: BIGTREETECH.Scylla.V1.0-SCH(2).pdf, nine sheets, Altium PDF dated 2024-07-25. Reviewed sheets 2, 4, 5, 7, 8, 9. This is schematic evidence, not a physical board test.

## Confirmed routing
Sheet 9: STM32H723VGT6 LQFP100, 25 MHz crystal. PC0 EN-X, PC2_C EN-Y, PE5 EN-Z, PE1 EN-E (A), PD5 Relay-CTR, PC5 SPINDLE_EN, PB0 SPINDLE_DIR, PB1 SPINDLE_PWM. PC2_C analog switch routing must be verified before GPIO output use. PA11 USB_N, PA12 USB_P. PA2 ESP-UTX, PA3 ESP-URX; PE8 ESP-IO4, PE9 ESP-IO0, PE10 ESP-RST. SD PC8/9/10/11 data, PC12 clock, PD2 command. K1 BOOT0, K2 RESET, J25 SWD.
Sheet 5: USB-C CC1/CC2 5.1k pulldowns, data common-mode choke L4, USB VBUS via F10, D25, JP3 to +5V. U6 AS1117-3.3 supplies MCU from MCU-5V. No dedicated VBUS sense route to MCU shown. Verify actual JP3 and rail voltages. Keep motor, V-MOS and VFD power physically isolated. No separate USB supply pins shown on this LQFP100 symbol; confirm package-specific supply requirements in ST DS13313/AN5419 before changing PWR registers.
Sheet 4: Relay-CTR has R50 10k pulldown, U3 isolation, Q4 S8050 coil switch with R55 pulldown. Contact wiring on installed CNC must be measured; coil off does not itself prove contactor off.
Sheet 7: spindle enable/direction optocoupler inputs are active high at MCU side. Sheet 8: TMC5160 driver enable routing through isolation; verify actual disabled output level and PC2_C path. No new actuator GPIO writes authorized.

## ESP32 blocking issue
Sheet 2: PE10 connects through R12 470 ohm to module symbol RT; EN separately pulled up by R13 10k. PE9 connects to GPIO0 via R15 2.2k. GPIO2 is pulled to ESP-3V3 by R17 10k. Espressif requires GPIO2 low or floating when entering serial ROM bootloader. Do not assume PE10 drives EN or assert automatic download mode; confirm physical module/pin mapping and GPIO2 strap. ESP32 UART transport code remains experimental. Do not bridge or restore flash until ROM entry is verified.
Reference: https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html
Reference: https://www.st.com/resource/en/datasheet/stm32h723vg.pdf

## Remaining gates
Authorized VID/PID, full STM32 readback, actual electrical measurement, grblHAL NVS/linker verification. No flashable production release authorized by this review.
