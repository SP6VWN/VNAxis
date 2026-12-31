#include "hw.h"
#include "ff.h"
#include "diskio.h"
static DSTATUS status=STA_NOINIT;
DSTATUS disk_initialize(BYTE d){if(d)return STA_NOINIT;return status=spi_flash_probe()?0:STA_NOINIT;}
DSTATUS disk_status(BYTE d){return d?STA_NOINIT:status;}
DRESULT disk_read(BYTE d,BYTE *p,LBA_t s,UINT n){if(d||!n||s>=32768||n>32768-s)return RES_PARERR;if(status)return RES_NOTRDY;while(n--){spi_flash_read(s++*512u,p,512);p+=512;now_ms();}return RES_OK;}
DRESULT disk_write(BYTE d,const BYTE *p,LBA_t s,UINT n){if(d||!n||s>=32768||n>32768-s)return RES_PARERR;if(status)return RES_NOTRDY;while(n--){if(!spi_flash_write_sector(s++,p)){status=STA_NOINIT;return RES_ERROR;}p+=512;}return RES_OK;}
DRESULT disk_ioctl(BYTE d,BYTE c,void *p){if(d)return RES_PARERR;if(status)return RES_NOTRDY;switch(c){case CTRL_SYNC:return RES_OK;case GET_SECTOR_COUNT:*(LBA_t*)p=32768;return RES_OK;case GET_SECTOR_SIZE:*(WORD*)p=512;return RES_OK;case GET_BLOCK_SIZE:*(DWORD*)p=8;return RES_OK;default:return RES_PARERR;}}
