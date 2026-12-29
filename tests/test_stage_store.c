#include "stage_store.h"
#include <assert.h>
#include <string.h>
static uint8_t data[1024], image[1024];
static bool fail_write,fail_sync,fail_read,discarded;
static bool create(void *c,uint32_t n){(void)c;return n==sizeof data;}
static bool write_at(void *c,uint32_t o,const uint8_t *p,size_t n){(void)c;if(fail_write)return false;memcpy(data+o,p,n);return true;}
static bool sync_media(void *c){(void)c;return !fail_sync;}
static bool read_at(void *c,uint32_t o,uint8_t *p,size_t n){(void)c;if(fail_read)return false;memcpy(p,data+o,n);return true;}
static void discard(void *c){(void)c;discarded=true;}
int main(void){
    scylla_stage_store s={0};
    scylla_stage_media m={0,create,write_at,sync_media,read_at,discard};
    image[2]=2;image[3]=0x20;image[4]=9;image[6]=2;image[7]=8;
    scylla_image_manifest manifest={SCYLLA_MANIFEST_MAGIC,SCYLLA_MANIFEST_VERSION,SCYLLA_APP_BASE,sizeof image,scylla_crc32(image,sizeof image)};
    for(unsigned scenario=0;scenario<5;scenario++){
        fail_write=scenario==1;fail_sync=scenario==2;fail_read=scenario==3;discarded=false;
        assert(scylla_stage_start(&s,&m,&manifest));
        assert(!scylla_stage_seal(&s));
        assert(!scylla_stage_append(&s,1,image,512));
        if(fail_write)assert(!scylla_stage_append(&s,0,image,512)&&s.failed);
        else{
            assert(scylla_stage_append(&s,0,image,512));
            assert(!scylla_stage_append(&s,0,image,512));
            assert(scylla_stage_append(&s,512,image+512,512));
            if(scenario==4)data[100]^=1;
            assert(scylla_stage_seal(&s)==(scenario==0));
            assert(!scylla_stage_append(&s,1024,image,1));
        }
        scylla_stage_cancel(&s);assert(discarded&&!s.active);
    }
    return 0;
}
