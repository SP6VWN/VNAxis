/* Shared calibration FAT helpers, GPL-3.0-or-later. Synchronous, no rendering while mounted. */
#pragma once
#include "ff.h"
#include <stdbool.h>
#include <stdint.h>
static inline uint32_t cal_crc_update(uint32_t c,const void *p,unsigned n){
 const uint8_t *b=p;while(n--){c^=*b++;for(unsigned j=0;j<8;j++)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}return c;
}
static inline bool cal_read(FIL *f,void *p,UINT n){UINT k=0;return f_read(f,p,n,&k)==FR_OK&&k==n;}
static inline bool cal_write(FIL *f,const void *p,UINT n){UINT k=0;return f_write(f,p,n,&k)==FR_OK&&k==n;}
static inline bool cal_dir(const char *p){FILINFO i;FRESULT r=f_mkdir(p);return r==FR_OK||(r==FR_EXIST&&f_stat(p,&i)==FR_OK&&(i.fattrib&AM_DIR));}
static inline bool cal_missing(FRESULT r){return r==FR_NO_FILE||r==FR_NO_PATH;}
