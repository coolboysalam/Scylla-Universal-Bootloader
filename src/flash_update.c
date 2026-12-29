#include "flash_update.h"
#include "boot_manager.h"
#include "stm32h7xx_hal.h"
#include <stddef.h>

#define SECTOR_BYTES 0x20000u
#define WORD_BYTES 32u

static bool allowed(uint32_t address, uint32_t length) {
    return address >= SCYLLA_APP_BASE && address < SCYLLA_APP_END &&
           length && length <= SCYLLA_APP_END-address;
}

/* Isolated HAL adapter, not yet invoked by startup or transport.
 * Requires working HAL tick, appropriate voltage and cache management. */
bool scylla_flash_erase_app_sector(uint32_t address) {
    if ((address & (SECTOR_BYTES-1u)) || !allowed(address, SECTOR_BYTES))
        return false;
    FLASH_EraseInitTypeDef e = {0};
    uint32_t sector_error = 0xffffffffu;
    e.TypeErase = FLASH_TYPEERASE_SECTORS;
    e.Banks = FLASH_BANK_1;
    e.Sector = (address-0x08000000u)/SECTOR_BYTES;
    e.NbSectors = 1u;
    e.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    if (HAL_FLASH_Unlock() != HAL_OK) return false;
    HAL_StatusTypeDef result = HAL_FLASHEx_Erase(&e, &sector_error);
    HAL_StatusTypeDef lock = HAL_FLASH_Lock();
    return result == HAL_OK && lock == HAL_OK;
}

bool scylla_flash_program_word(uint32_t address, const uint8_t data[32]) {
    if (!data || (address & (WORD_BYTES-1u)) || !allowed(address, WORD_BYTES))
        return false;
    uint32_t aligned[8] __attribute__((aligned(32)));
    uint8_t *bytes = (uint8_t *)aligned;
    for (unsigned i=0; i<WORD_BYTES; ++i) bytes[i] = data[i];
    if (HAL_FLASH_Unlock() != HAL_OK) return false;
    HAL_StatusTypeDef result = HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, address, (uint32_t)(uintptr_t)aligned);
    HAL_StatusTypeDef lock = HAL_FLASH_Lock();
    if (result != HAL_OK || lock != HAL_OK) return false;
    /* Hardware readback requires D-cache disabled or invalidated by caller. */
    const volatile uint8_t *flash = (const volatile uint8_t *)(uintptr_t)address;
    for (unsigned i=0; i<WORD_BYTES; ++i)
        if (flash[i] != bytes[i]) return false;
    return true;
}
