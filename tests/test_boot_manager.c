#include "boot_manager.h"
#include <assert.h>
#include <stdio.h>
extern int scylla_app_range_valid(uint32_t, uint32_t);
int main(void) {
    assert(scylla_crc32((const uint8_t *)"123456789",9)==0xcbf43926u);
    assert(scylla_crc32((const uint8_t *)"",0)==0);
    assert(scylla_vectors_valid(0x20020000u,SCYLLA_APP_BASE+0x101u,0x200u));
    assert(!scylla_vectors_valid(0xffffffffu,SCYLLA_APP_BASE+0x101u,0x200u));
    assert(!scylla_vectors_valid(0x20020000u,SCYLLA_APP_BASE+0x100u,0x200u));
    assert(!scylla_vectors_valid(0x20020000u,SCYLLA_APP_END+1u,0x200u));
    assert(!scylla_vectors_valid(0x20020000u,SCYLLA_APP_BASE+0x101u,0xffffffffu));
    assert(scylla_select_mode(false,true)==SCYLLA_RUN_APP);
    assert(scylla_select_mode(true,true)==SCYLLA_RECOVERY);
    assert(scylla_select_mode(false,false)==SCYLLA_RECOVERY);
    assert(scylla_app_range_valid(SCYLLA_APP_BASE,SCYLLA_APP_END-SCYLLA_APP_BASE));
    assert(!scylla_app_range_valid(SCYLLA_APP_BASE-1u,1));
    assert(!scylla_app_range_valid(SCYLLA_APP_END-1u,2));
    assert(!scylla_app_range_valid(SCYLLA_APP_BASE,0xffffffffu));
    puts("Boot decision and range tests passed");
    return 0;
}
