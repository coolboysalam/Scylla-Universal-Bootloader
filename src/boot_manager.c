#include "boot_manager.h"
#include <stddef.h>

uint32_t scylla_crc32(const uint8_t *data, size_t n) {
    uint32_t crc = 0xffffffffu;
    while (n--) {
        crc ^= *data++;
        for (unsigned i=0; i<8; ++i)
            crc = (crc >> 1) ^ (0xedb88320u & (0u-(crc & 1u)));
    }
    return ~crc;
}

static bool stack_valid(uint32_t sp) {
    /* Conservative subset: DTCM and AXI SRAM. One-past-end initial SP allowed. */
    return !(sp & 7u) &&
        ((sp > 0x20000000u && sp <= 0x20020000u) ||
         (sp > 0x24000000u && sp <= 0x24050000u));
}

bool scylla_vectors_valid(uint32_t sp, uint32_t pc, uint32_t length) {
    if (length < 8u || length > SCYLLA_APP_END-SCYLLA_APP_BASE || !stack_valid(sp) || !(pc & 1u))
        return false;
    pc &= ~1u;
    return pc >= SCYLLA_APP_BASE+8u && pc-SCYLLA_APP_BASE < length;
}

enum scylla_mode scylla_select_mode(bool recovery_requested, bool image_verified) {
    return (!recovery_requested && image_verified) ? SCYLLA_RUN_APP : SCYLLA_RECOVERY;
}
