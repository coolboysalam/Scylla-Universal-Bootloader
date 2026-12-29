#!/usr/bin/env bash
set -euo pipefail
if [[ "${SCYLLA_CI_ONLY:-}" == YES ]]; then
  SCYLLA_USB_VID=0
  SCYLLA_USB_PID=0
  extra=(-DSCYLLA_CI_ONLY=1)
else
  extra=()
: "${SCYLLA_USB_VID:?Authorized VID required}"
: "${SCYLLA_USB_PID:?Authorized PID required}"
[[ "${SCYLLA_BENCH_CONFIRMED:-}" == YES ]] || { echo "Bench validation attestation required"; exit 1; }
for id in "$SCYLLA_USB_VID" "$SCYLLA_USB_PID"; do
  [[ "$id" =~ ^0x[0-9a-fA-F]{1,4}$ ]] && (( id > 0 && id < 65536 )) || exit 1
done
fi
CUBE=vendor/STM32CubeH7
HAL="$CUBE/Drivers/STM32H7xx_HAL_Driver"
CMSIS="$CUBE/Drivers/CMSIS"
USB=vendor/USB_Device
mkdir -p build/bench
flags=("${extra[@]}" -mcpu=cortex-m7 -mthumb -mfloat-abi=soft -Os -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -DSTM32H723xx -DSCYLLA_BENCH_CONFIRMED=1 -DSCYLLA_USB_VID="$SCYLLA_USB_VID" -DSCYLLA_USB_PID="$SCYLLA_USB_PID" -Isrc -I"$CMSIS/Include" -I"$CMSIS/Device/ST/STM32H7xx/Include" -I"$HAL/Inc" -I"$USB/Core/Inc" -I"$USB/Class/CDC/Inc")
sources=(src/startup.S src/bench_entry.c src/bench_runtime.c src/boot_policy.c src/integration_timebase.c src/usb_memory.c src/board_io.c src/clock_init.c src/usb_board_init.c src/usb_lowlevel.c src/usb_descriptors.c src/usb_device_start.c src/usb_cdc_adapter.c src/cdc_transport.c src/esp_bridge.c src/boot_manager.c src/wire_frame.c src/bridge_mode.c src/transfer_check.c src/sd_block.c
"$CMSIS/Device/ST/STM32H7xx/Source/Templates/system_stm32h7xx.c"
"$HAL/Src/stm32h7xx_hal.c" "$HAL/Src/stm32h7xx_hal_cortex.c" "$HAL/Src/stm32h7xx_hal_rcc.c" "$HAL/Src/stm32h7xx_hal_rcc_ex.c" "$HAL/Src/stm32h7xx_hal_gpio.c" "$HAL/Src/stm32h7xx_hal_pwr.c" "$HAL/Src/stm32h7xx_hal_pwr_ex.c" "$HAL/Src/stm32h7xx_hal_pcd.c" "$HAL/Src/stm32h7xx_hal_pcd_ex.c" "$HAL/Src/stm32h7xx_ll_usb.c" "$HAL/Src/stm32h7xx_hal_sd.c" "$HAL/Src/stm32h7xx_hal_sd_ex.c" "$HAL/Src/stm32h7xx_ll_sdmmc.c"
"$USB/Core/Src/usbd_core.c" "$USB/Core/Src/usbd_ctlreq.c" "$USB/Core/Src/usbd_ioreq.c" "$USB/Class/CDC/Src/usbd_cdc.c")
out=build/bench/Scylla-Bootloader-Bench
if [[ "${SCYLLA_CI_ONLY:-}" == YES ]]; then out=build/bench/CI-NOT-FOR-FLASH; fi
arm-none-eabi-gcc "${flags[@]}" -nostartfiles --specs=nano.specs --specs=nosys.specs -T linker/scylla_boot.ld -Wl,--build-id=none,--gc-sections,-Map="$out.map" -Wl,-u,scylla_bench_start,-u,scylla_bench_poll,-u,scylla_bench_read_sd,-u,SysTick_Handler,-u,OTG_HS_IRQHandler "${sources[@]}" -o "$out.elf"
arm-none-eabi-objcopy -O binary "$out.elf" "$out.bin"
arm-none-eabi-objcopy -O ihex "$out.elf" "$out.hex"
[[ $(wc -c < "$out.bin") -le 131072 ]]
python3 tools/validate_bench.py "$out"
arm-none-eabi-size "$out.elf"
(cd build/bench && sha256sum "$(basename "$out")".{bin,hex,elf,map} > SHA256SUMS.txt)
