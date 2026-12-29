#ifndef SCYLLA_BOOT_MANAGER_H
#define SCYLLA_BOOT_MANAGER_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#define SCYLLA_APP_BASE 0x08020000u
#define SCYLLA_APP_END  0x080E0000u
enum scylla_mode { SCYLLA_RECOVERY, SCYLLA_RUN_APP };
uint32_t scylla_crc32(const uint8_t *data, size_t n);
bool scylla_vectors_valid(uint32_t sp, uint32_t pc, uint32_t length);
enum scylla_mode scylla_select_mode(bool recovery_requested, bool image_verified);
#endif
