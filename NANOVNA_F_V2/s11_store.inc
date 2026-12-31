/* S11/LW storage. Included after properties_t/checksum. Scratch is the LCD band,
 * exclusive only during synchronous read/write, never retained across rendering.
 * GPL-3.0-or-later. The old FLASH slots are not read or written by this backend. */
#include "cal_fs.h"
#define S11_MAGIC 0x31434c53u /* SLC1 */
typedef struct { uint32_t magic,version,slot,generation,crc; } s11_disk_header;
typedef enum { S11_MISSING,S11_VALID,S11_BAD,S11_FOREIGN,S11_IO } s11_state;
/* Same header layout as properties_t, independently typed: metadata only. */
typedef struct {
 uint32_t magic;
 freq_t _cal_frequency0,_cal_frequency1,_frequency0,_frequency1;
 uint16_t _cal_status,_sweep_points,_cal_sweep_points;
 uint8_t _reserved,_spare;
} cal_info_t;
_Static_assert(sizeof(cal_info_t)==offsetof(properties_t,_cal_data),"metadata layout");
_Static_assert(sizeof(properties_t)<=sizeof spi_buffer,"cal read scratch");
static cal_info_t s11_info[SAVEAREA_MAX];
static bool s11_info_valid[SAVEAREA_MAX];
static bool s11_info_ready;
static void s11_path(char p[24],unsigned id,unsigned bank){
 /* Separate namespace for incompatible S11 records. */
 memcpy(p,"0:/CAL/S11/S11V2_0A.CAL",24); p[17]=(char)('0'+id);p[18]=(char)('A'+bank);
}
static bool s11_valid(const properties_t *p,unsigned id){
 static const uint32_t lo[]={1500000u,30000000u,300000000u,1000000000u,0,50000u,600000000u};
 static const uint32_t hi[]={30000000u,300000000u,600000000u,1500000000u,0,1500000u,1000000000u};
 if(id>=SAVEAREA_MAX||p->_cal_sweep_points!=SWEEP_POINTS_MAX||
    (id!=4&&(p->_cal_frequency0!=lo[id]||p->_cal_frequency1!=hi[id])))return false;
 if(p->magic!=FV2_MAGIC||p->checksum!=checksum(p,offsetof(properties_t,checksum))||
 (p->_cal_status&(CALSTAT_ED|CALSTAT_ES|CALSTAT_ER|CALSTAT_APPLY))!=(CALSTAT_ED|CALSTAT_ES|CALSTAT_ER|CALSTAT_APPLY)||
 p->_cal_sweep_points<2||p->_cal_sweep_points>SWEEP_POINTS_MAX||
 p->_sweep_points<SWEEP_POINTS_MIN||p->_sweep_points>MEASURE_POINTS_MAX||
 p->_cal_frequency0<FREQUENCY_MIN||p->_cal_frequency1>FREQUENCY_MAX||p->_cal_frequency0>=p->_cal_frequency1||
 p->_frequency0<FREQUENCY_MIN||p->_frequency1>FREQUENCY_MAX||p->_frequency0>p->_frequency1||
 (id==5&&!LW_PROPS_OK(p)))return false;
 for(unsigned k=0;k<3;k++)for(unsigned i=0;i<p->_cal_sweep_points;i++)for(unsigned j=0;j<2;j++)if(!isfinite(p->_cal_data[k][i][j]))return false;
 return true;
}
static s11_state s11_inspect(unsigned id,unsigned bank,s11_disk_header *out,properties_t *p){
 char path[24];s11_path(path,id,bank);FIL f;FRESULT e=f_open(&f,path,FA_READ);
 if(cal_missing(e))return S11_MISSING;
 if(e!=FR_OK)return S11_IO;
 s11_disk_header h={0};s11_state r=S11_IO;
 if(f_size(&f)<4){r=S11_FOREIGN;goto done;}
 if(!cal_read(&f,&h.magic,4))goto done;
 if(h.magic!=S11_MAGIC){r=S11_FOREIGN;goto done;}
 if(f_size(&f)!=sizeof h+sizeof *p){r=S11_BAD;goto done;}
 if(!cal_read(&f,(uint8_t*)&h+4,sizeof h-4))goto done;
 if(h.version!=2||h.slot!=id){r=S11_FOREIGN;goto done;}
 if(!cal_read(&f,p,sizeof *p))goto done;
 if(!h.generation||~cal_crc_update(cal_crc_update(~0u,&h,offsetof(s11_disk_header,crc)),p,sizeof *p)!=h.crc||!s11_valid(p,id)){r=S11_BAD;goto done;}
 *out=h;r=S11_VALID;
 done:if(f_close(&f)!=FR_OK)r=S11_IO;return r;
}
static int s11_latest(const s11_state s[2],const s11_disk_header h[2]){
 return s[0]==S11_VALID?(s[1]==S11_VALID&&h[1].generation>h[0].generation?1:0):s[1]==S11_VALID?1:-1;
}
static bool s11_read_mounted(unsigned id,properties_t *p){
 s11_disk_header h[2]={{0}};s11_state s[2];s[0]=s11_inspect(id,0,&h[0],p);s[1]=s11_inspect(id,1,&h[1],p);
 int k=s11_latest(s,h);if(k<0)return false;
 s11_disk_header v;return s11_inspect(id,k,&v,p)==S11_VALID&&!memcmp(&h[k],&v,sizeof v);
}
static void s11_cache_set(unsigned id,const properties_t *p){s11_info_valid[id]=p!=0;if(p)memcpy(&s11_info[id],p,sizeof(cal_info_t));}
static void s11_refresh(void){
 FATFS fs;properties_t *p=(properties_t *)(void*)spi_buffer;
 bool mount=f_mount(&fs,"0:",1)==FR_OK;
 for(unsigned id=0;id<SAVEAREA_MAX;id++)s11_cache_set(id,mount&&s11_read_mounted(id,p)?p:0);
 f_mount(0,"0:",0);s11_info_ready=true;
}
static const cal_info_t *get_cal_info(int id){
 if(id<0||id>=SAVEAREA_MAX)return NULL;
 if(!s11_info_ready)s11_refresh();
 return s11_info_valid[id]?&s11_info[id]:NULL;
}
static const properties_t *s11_get(int id){
 FATFS fs;properties_t *p=(properties_t *)(void*)spi_buffer;
 bool ok=f_mount(&fs,"0:",1)==FR_OK&&s11_read_mounted(id,p);
 f_mount(0,"0:",0);s11_cache_set(id,ok?p:0);return ok?p:NULL;
}
static int s11_save(int id){
 if(!s11_valid(&current_props,id))return -1;
 if(!s11_info_ready)s11_refresh();
 FATFS fs;FIL f;properties_t *p=(properties_t *)(void*)spi_buffer;bool ok=false;
 root_nor_workspace((uint8_t*)spi_buffer);
 if(f_mount(&fs,"0:",1)!=FR_OK||!cal_dir("0:/CAL")||!cal_dir("0:/CAL/S11"))goto done;
 s11_disk_header h[2]={{0}};s11_state s[2];s[0]=s11_inspect(id,0,&h[0],p);s[1]=s11_inspect(id,1,&h[1],p);
 if(s[0]==S11_IO||s[1]==S11_IO)goto done;
 int k=s11_latest(s,h),dst=k>=0?1-k:0;
 if(k<0&&s[dst]==S11_FOREIGN)dst=1;
 if(s[dst]==S11_FOREIGN||(k>=0&&h[k].generation==UINT32_MAX))goto done;
 s11_disk_header v={S11_MAGIC,2,(uint32_t)id,k>=0?h[k].generation+1:1,0};
 v.crc=~cal_crc_update(cal_crc_update(~0u,&v,offsetof(s11_disk_header,crc)),&current_props,sizeof current_props);
 char path[24];s11_path(path,id,dst);
 if(f_open(&f,path,FA_WRITE|(s[dst]==S11_MISSING?FA_CREATE_NEW:FA_CREATE_ALWAYS))!=FR_OK)goto done;
 ok=cal_write(&f,&v,sizeof v)&&cal_write(&f,&current_props,sizeof current_props);
 if(f_close(&f)!=FR_OK)ok=false;
 if(ok){s11_disk_header w;ok=s11_inspect(id,dst,&w,p)==S11_VALID&&!memcmp(&v,&w,sizeof v)&&!memcmp(p,&current_props,sizeof *p);}
 done:f_mount(0,"0:",0);root_nor_workspace(0);
 /* Re-read whichever bank is actually valid, including on write failure. */
 s11_get(id);return ok?0:-1;
}
