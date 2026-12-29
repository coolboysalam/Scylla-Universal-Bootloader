#include <stdint.h>
#define FLASH_BASE 0x08000000u
#define BOOT_END 0x08020000u
#define APP_END 0x080E0000u
#define FLASH_END 0x08100000u
#define SECTOR_SIZE 0x20000u
_Static_assert(BOOT_END-FLASH_BASE == SECTOR_SIZE, "boot size");
_Static_assert(APP_END-BOOT_END == 6u*SECTOR_SIZE, "app size");
_Static_assert(FLASH_END-APP_END == SECTOR_SIZE, "settings reservation");
/* No hardware writes. This is a compilation probe only. */
int scylla_app_range_valid(uint32_t address, uint32_t length) {
    return length != 0u && address >= BOOT_END && address < APP_END && length <= APP_END-address;
}
