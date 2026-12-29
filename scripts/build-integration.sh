#!/usr/bin/env bash
set -euo pipefail
CUBE=vendor/STM32CubeH7
HAL="$CUBE/Drivers/STM32H7xx_HAL_Driver"
CMSIS="$CUBE/Drivers/CMSIS"
USB=vendor/USB_Device
FAT=vendor/FatFs/source
mkdir -p build/integration
flags=(-mcpu=cortex-m7 -mthumb -mfloat-abi=soft -Os -g -ffreestanding -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -DSTM32H723xx -DSCYLLA_SD_STAGING=1 -DSCYLLA_GUARDED_BOOT=1 -DSCYLLA_USB_VID=0 -DSCYLLA_USB_PID=0 -Isrc -I"$CMSIS/Include" -I"$CMSIS/Device/ST/STM32H7xx/Include" -I"$HAL/Inc" -I"$USB/Core/Inc" -I"$USB/Class/CDC/Inc" -I"$FAT")
sources=(src/startup.S src/flash_guard.S src/flash_guard.c src/app_handoff.S src/app_launch.c src/usb_integration_entry.c src/recovery_runtime.c src/bench_runtime.c src/integration_timebase.c src/usb_memory.c src/board_io.c src/clock_init.c src/usb_board_init.c src/usb_lowlevel.c src/usb_descriptors.c src/usb_device_start.c src/usb_cdc_adapter.c src/cdc_transport.c src/esp_bridge.c src/boot_manager.c src/boot_policy.c src/image_manifest.c src/manifest_record.c src/update_manager.c src/update_protocol.c src/wire_frame.c src/bridge_mode.c src/transfer_check.c src/stream_update.c src/stage_store.c src/stage_protocol.c src/sd_stage.c src/sd_block.c src/sd_diskio.c src/sd_firmware.c "$FAT/ff.c" src/memory_contract.c src/flash_update.c
"$CMSIS/Device/ST/STM32H7xx/Source/Templates/system_stm32h7xx.c"
"$HAL/Src/stm32h7xx_hal.c" "$HAL/Src/stm32h7xx_hal_cortex.c" "$HAL/Src/stm32h7xx_hal_rcc.c" "$HAL/Src/stm32h7xx_hal_rcc_ex.c" "$HAL/Src/stm32h7xx_hal_gpio.c" "$HAL/Src/stm32h7xx_hal_pwr.c" "$HAL/Src/stm32h7xx_hal_pwr_ex.c" "$HAL/Src/stm32h7xx_hal_pcd.c" "$HAL/Src/stm32h7xx_hal_pcd_ex.c" "$HAL/Src/stm32h7xx_ll_usb.c" "$HAL/Src/stm32h7xx_hal_sd.c" "$HAL/Src/stm32h7xx_hal_sd_ex.c" "$HAL/Src/stm32h7xx_ll_sdmmc.c" "$HAL/Src/stm32h7xx_hal_flash.c" "$HAL/Src/stm32h7xx_hal_flash_ex.c"
"$USB/Core/Src/usbd_core.c" "$USB/Core/Src/usbd_ctlreq.c" "$USB/Core/Src/usbd_ioreq.c" "$USB/Class/CDC/Src/usbd_cdc.c")
objects=()
for source in "${sources[@]}"; do
    obj="build/integration/$(basename "$source").o"
    arm-none-eabi-gcc "${flags[@]}" -c "$source" -o "$obj"
    objects+=("$obj")
done
arm-none-eabi-gcc "${flags[@]}" -nostartfiles --specs=nano.specs --specs=nosys.specs -T linker/scylla_boot.ld -Wl,--build-id=none,--gc-sections,-Map=build/usb-integration-NOT-FOR-FLASH.map -Wl,-u,scylla_flash_guard_read,-u,HardFault_Handler,-u,scylla_cdc_configure_install,-u,scylla_sd_stage_media,-u,scylla_stage_start,-u,scylla_stage_append,-u,scylla_stage_seal,-u,scylla_stage_cancel,-u,scylla_bench_start,-u,scylla_bench_poll,-u,scylla_bench_read_sd,-u,scylla_clock_prepare_sd,-u,scylla_boot_decide,-u,scylla_recovery_start,-u,scylla_recovery_poll,-u,scylla_sd_update_candidate,-u,scylla_sd_open,-u,scylla_sd_read,-u,scylla_sd_count,-u,scylla_stream_update,-u,scylla_dispatch,-u,scylla_update_image,-u,scylla_record_encode,-u,scylla_record_decode,-u,scylla_try_launch,-u,scylla_image_verify,-u,scylla_usb_integration_probe,-u,scylla_cdc_poll,-u,scylla_cdc_service,-u,scylla_flash_erase_app_sector,-u,scylla_flash_program_word,-u,SysTick_Handler,-u,OTG_HS_IRQHandler "${objects[@]}" -o build/usb-integration-NOT-FOR-FLASH.elf
arm-none-eabi-size build/usb-integration-NOT-FOR-FLASH.elf
arm-none-eabi-nm -u build/usb-integration-NOT-FOR-FLASH.elf
arm-none-eabi-readelf -h -l build/usb-integration-NOT-FOR-FLASH.elf
