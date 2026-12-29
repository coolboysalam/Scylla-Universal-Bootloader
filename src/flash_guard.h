#ifndef SCYLLA_FLASH_GUARD_H
#define SCYLLA_FLASH_GUARD_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Clean-reset foreground reads only; cache disabled. No flash writes.
 * A precise ECC fault at the guarded instruction fails the read.
 * All other faults halt. Requires hardware fault-injection validation. */
bool scylla_flash_guard_read(uint32_t address,uint8_t *out,size_t length);
#endif
