#ifndef SCYLLA_FLASH_UPDATE_H
#define SCYLLA_FLASH_UPDATE_H
#include <stdbool.h>
#include <stdint.h>
/* STM32H723 flash words are 32 bytes. Caller must verify image before erase,
 * disconnect actuator power, and use only in the recovery environment. */
bool scylla_flash_erase_app_sector(uint32_t address);
bool scylla_flash_program_word(uint32_t address, const uint8_t data[32]);
#endif
