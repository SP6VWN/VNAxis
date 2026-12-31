/* VNAxis adaptation by SP6VWN. Modification reference date: 2026-12-27.
 * Notice added 2026-12-31; reference date is not a claim of the last edit.
 * Existing upstream attribution and license terms remain unchanged. */
/* GPL-3.0-or-later. Independent S21 calibration records in existing FAT volume. */
#include "s21_cal.h"
#include "hw.h"
#include "ff.h"
#include "cal_fs.h"
#include <math.h>
#include <string.h>
#include <stddef.h>
_Static_assert(sizeof(s21_cal_header)==32,"header layout");
_Static_assert(sizeof(float)==4,"float layout");
#define BYTES (S21_CAL_N*2u*sizeof(float))
static const char *const paths[]={"0:/file/S21CA.CAL","0:/file/S21CB.CAL"};
static const char *const grid_paths[]={"0:/file/S21GA.CAL","0:/file/S21GB.CAL"};
#ifdef SP6VWN_CAL_STORAGE
/* 8.3-compatible path: exact endpoints in hexadecimal, separate A/B per count. */
static void hex8(char *p,uint32_t v){for(int i=7;i>=0;i--){p[i]="0123456789ABCDEF"[v&15];v>>=4;}}
static void grid_bank(char path[2][48],const char *bank[2],uint32_t lo,uint32_t hi,uint16_t n){
 for(unsigned k=0;k<2;k++){
  char *p=path[k];strcpy(p,"0:/CAL/S21/00000000/00000000/P000A.CAL");
  hex8(p+11,lo);hex8(p+20,hi);p[30]='0'+n/100;p[31]='0'+n/10%10;p[32]='0'+n%10;p[33]='A'+k;bank[k]=p;
 }
}
static bool grid_dirs(const char *path){
 char dir[48];strcpy(dir,path);dir[28]=0;
 if(!cal_dir("0:/CAL")||!cal_dir("0:/CAL/S21"))return false;
 char upper[20];memcpy(upper,dir,19);upper[19]=0;
 return cal_dir(upper)&&cal_dir(dir);
}
#endif
static bool finite_pair(const float a[2]){return isfinite(a[0])&&isfinite(a[1]);}
static bool pair_ok(const float t[2],const float x[2],bool isolation){
 if(!finite_pair(t)||!finite_pair(x))return false;
 float a=hypotf(t[0],t[1]),b=hypotf(x[0],x[1]);
 if(!isfinite(a)||!isfinite(b)||a<0.1f||a>2.f)return false;
 if(isolation?b>a*0.1f:b!=0.f)return false;
 float d=hypotf(t[0]-x[0],t[1]-x[1]);return isfinite(d)&&d>=0.1f;
}
bool s21_cal_thru_grid_ok(const float t[][2],uint16_t n){
 if(!t||n<2||n>S21_MAX_POINTS)return false;
 const float z[2]={0,0};
 for(unsigned i=0;i<n;i++)if(!pair_ok(t[i],z,false))return false;
 return true;
}
bool s21_cal_pair_grid_ok(const float t[][2],const float x[][2],bool isolation,uint16_t n){
 if(!t||!x||n<2||n>S21_MAX_POINTS)return false;
 for(unsigned i=0;i<n;i++)if(!pair_ok(t[i],x[i],isolation))return false;
 return true;
}
bool s21_cal_thru_ok(const float t[][2]){return s21_cal_thru_grid_ok(t,S21_CAL_N);}
bool s21_cal_pair_ok(const float t[][2],const float x[][2],bool i){return s21_cal_pair_grid_ok(t,x,i,S21_CAL_N);}
static bool grid_ok(uint32_t lo,uint32_t hi,uint16_t n){return lo>=S21_CAL_LO&&hi<=S21_CAL_HI&&lo<hi&&(n==101||n==201||n==301)&&hi-lo>=n-1u;}
static bool header_ok(const s21_cal_header*h){return h&&h->magic==S21_CAL_MAGIC&&h->generation&&!(h->flags&~S21_CAL_ISOLIN)&&((h->version==1&&h->lo==S21_CAL_LO&&h->hi==S21_CAL_HI&&h->n==S21_CAL_N)||(h->version==2&&h->n<=S21_MAX_POINTS&&grid_ok(h->lo,h->hi,h->n)));}
uint32_t s21_grid_hz(uint32_t lo,uint32_t hi,uint16_t n,uint16_t i){return n>=2&&i<n&&lo<=hi?lo+(uint32_t)((uint64_t)(hi-lo)*i/(n-1)):0;}
/* Every frequency must be an EXACT member, not merely inside coverage. */
static int exact_index(const s21_cal_header*h,uint32_t hz){
 if(hz<h->lo||hz>h->hi)return -1;
 uint32_t i=(uint32_t)(((uint64_t)(hz-h->lo)*(h->n-1)+(h->hi-h->lo)-1)/(h->hi-h->lo));
 return i<h->n&&s21_grid_hz(h->lo,h->hi,h->n,i)==hz?(int)i:-1;
}
bool s21_cal_covers(const s21_cal_header*h,uint32_t lo,uint32_t hi,uint16_t n){
 if(!header_ok(h)||!grid_ok(lo,hi,n)||n>h->n)return false;
 for(uint16_t i=0;i<n;i++)if(exact_index(h,s21_grid_hz(lo,hi,n,i))<0)return false;
 return true;
}
s21_result s21_cal_correct_grid_point(const s21_cal_header*h,uint32_t lo,uint32_t hi,uint16_t n,uint16_t i,const float t[][2],const float x[][2],s21_complex m,s21_complex*out){
 if(!header_ok(h)||!grid_ok(lo,hi,n)||i>=n||!t||!x||!out)return S21_INVALID;
 int j=exact_index(h,s21_grid_hz(lo,hi,n,i));
 if(j<0||!pair_ok(t[j],x[j],h->flags&S21_CAL_ISOLIN))return S21_INVALID;
 s21_complex a={m.re-x[j][0],m.im-x[j][1]},b={t[j][0]-x[j][0],t[j][1]-x[j][1]};
 return s21_ratio(a,b,true,false,0.1f,out);
}
#define crc_update cal_crc_update
static uint32_t crc_start(const s21_cal_header*h){return crc_update(~0u,h,offsetof(s21_cal_header,crc));}
static bool read_exact(FIL*f,void*p,UINT n){UINT k=0;return f_read(f,p,n,&k)==FR_OK&&k==n;}
static bool write_exact(FIL*f,const void*p,UINT n){UINT k=0;return f_write(f,p,n,&k)==FR_OK&&k==n;}
typedef enum { MISSING, VALID, OWN_BAD, FOREIGN, IO_ERROR } record_state;
/* Validate entire record including numeric constraints, without a 3.2 KB local buffer.
 * With optional output arrays, output is private until a full VALID return. */
static record_state inspect(const char *const *bank,unsigned slot,s21_cal_header*h,float t[][2],float x[][2]){
 FIL f;FRESULT e=f_open(&f,bank[slot],FA_READ);if(cal_missing(e))return MISSING;if(e!=FR_OK)return IO_ERROR;
 record_state r=IO_ERROR;s21_cal_header a={0};
 if(f_size(&f)<4){r=FOREIGN;goto done;}
 if(!read_exact(&f,&a.magic,4))goto done;
 if(a.magic!=S21_CAL_MAGIC){r=FOREIGN;goto done;}
 if(f_size(&f)<sizeof a){r=OWN_BAD;goto done;}
 if(!read_exact(&f,(uint8_t*)&a+4,sizeof a-4))goto done;
 if(a.version!=(bank==paths?1u:2u)){r=FOREIGN;goto done;}
 if(!header_ok(&a)||f_size(&f)!=sizeof a+16u*a.n){r=OWN_BAD;goto done;}
#ifdef SP6VWN_CAL_STORAGE
 char expected[2][48];const char *b[2];grid_bank(expected,b,a.lo,a.hi,a.n);
 if(strcmp(bank[slot],b[slot])){r=FOREIGN;goto done;}
#endif
 /* Stored pairs interleaved T,I per frequency: check point and update CRC in one pass. */
 uint32_t crc=crc_start(&a);bool numeric=true;
 for(unsigned i=0;i<a.n;i++){
  float v[2][2];if(!read_exact(&f,v,sizeof v))goto done;
  crc=crc_update(crc,v,sizeof v);if(!pair_ok(v[0],v[1],a.flags&S21_CAL_ISOLIN))numeric=false;
  if(t)memcpy(t[i],v[0],sizeof v[0]);
  if(x)memcpy(x[i],v[1],sizeof v[1]);
 }
 if(~crc!=a.crc||!numeric){r=OWN_BAD;goto done;}
 *h=a;r=VALID;
 done:if(f_close(&f)!=FR_OK)r=IO_ERROR;return r;
}
static bool mount_disk(FATFS *fs){
#ifdef SP6VWN_CAL_STORAGE
 return f_mount(fs,"0:",1)==FR_OK;
#else
 FILINFO info;return f_mount(fs,"0:",1)==FR_OK&&f_stat("0:/file",&info)==FR_OK&&(info.fattrib&AM_DIR);
#endif
}
static int latest(const record_state s[2],const s21_cal_header h[2]){
 if(s[0]==VALID&&s[1]==VALID)return h[1].generation>h[0].generation?1:0;
 return s[0]==VALID?0:s[1]==VALID?1:-1;
}
static s21_cal_disk load_bank(const char *const *bank,s21_cal_header*h,float t[][2],float x[][2],uint32_t lo,uint32_t hi,uint16_t n){
 if(!h)return S21_CAL_DISK_ERROR;
 *h=(s21_cal_header){0};FATFS fs;s21_cal_disk result=S21_CAL_DISK_ERROR;
 if(mount_disk(&fs)){
  s21_cal_header a[2]={{0}};record_state s[2]={inspect(bank,0,&a[0],0,0),inspect(bank,1,&a[1],0,0)};int k=latest(s,a);
  if(k>=0){if(n&&!s21_cal_covers(&a[k],lo,hi,n))result=S21_CAL_NONE;else if(inspect(bank,k,h,t,x)==VALID)result=S21_CAL_SAVED;}
  else if(s[0]==MISSING&&s[1]==MISSING)result=S21_CAL_NONE;
 }
 f_mount(0,"0:",0);return result;
}
#ifdef SP6VWN_CAL_STORAGE
/* Same endpoints: exact point count first, then an exact subset of a denser grid.
 * Do not interpolate or select a different range automatically. */
static const uint16_t grid_counts[]={101,201,301};
static s21_cal_disk load_profile(s21_cal_header*h,float t[][2],float x[][2],uint32_t lo,uint32_t hi,uint16_t stored,uint16_t requested){
 char path[2][48];const char *bank[2];grid_bank(path,bank,lo,hi,stored);
 return load_bank(bank,h,t,x,lo,hi,requested);
}
s21_cal_disk s21_cal_load_grid(s21_cal_header*h,float t[][2],float x[][2],uint32_t lo,uint32_t hi,uint16_t n){
 if(!grid_ok(lo,hi,n)||!h)return S21_CAL_DISK_ERROR;
 s21_cal_disk d=load_profile(h,t,x,lo,hi,n,n);if(d==S21_CAL_SAVED)return d;
 bool error=d==S21_CAL_DISK_ERROR;
 for(unsigned k=0;k<3;k++)if(grid_counts[k]>n){d=load_profile(h,t,x,lo,hi,grid_counts[k],n);if(d==S21_CAL_SAVED)return d;error|=d==S21_CAL_DISK_ERROR;}
 *h=(s21_cal_header){0};return error?S21_CAL_DISK_ERROR:S21_CAL_NONE;
}
s21_cal_disk s21_cal_load(s21_cal_header*h,float t[][2],float x[][2]){return s21_cal_load_grid(h,t,x,S21_CAL_LO,S21_CAL_HI,S21_CAL_N);}
void s21_cal_summary_grid(s21_cal_header h[2],s21_cal_disk state[2],uint32_t lo,uint32_t hi,uint16_t n){
 memset(h,0,2*sizeof *h);state[0]=s21_cal_load_grid(&h[0],0,0,lo,hi,n);state[1]=S21_CAL_NONE;
 if(state[0]==S21_CAL_SAVED)return;
 bool error=false;
 for(unsigned k=0;k<3;k++)if(grid_counts[k]!=n){s21_cal_header tmp;s21_cal_disk d=load_profile(&tmp,0,0,lo,hi,grid_counts[k],grid_counts[k]);if(d==S21_CAL_SAVED){h[1]=tmp;state[1]=d;return;}error|=d==S21_CAL_DISK_ERROR;}
 if(error)state[1]=S21_CAL_DISK_ERROR;
}
void s21_cal_summary(s21_cal_header h[2],s21_cal_disk state[2]){s21_cal_summary_grid(h,state,S21_CAL_LO,S21_CAL_HI,S21_CAL_N);}
#else
s21_cal_disk s21_cal_load(s21_cal_header*h,float t[][2],float x[][2]){return load_bank(paths,h,t,x,0,0,0);}
s21_cal_disk s21_cal_load_grid(s21_cal_header*h,float t[][2],float x[][2],uint32_t lo,uint32_t hi,uint16_t n){
 if(!grid_ok(lo,hi,n)||!h)return S21_CAL_DISK_ERROR;
 s21_cal_disk a=load_bank(grid_paths,h,t,x,lo,hi,n);
 if(a==S21_CAL_SAVED)return a;
 s21_cal_disk b=load_bank(paths,h,t,x,lo,hi,n);
 return b==S21_CAL_SAVED?b:a==S21_CAL_DISK_ERROR? a:b;
}
void s21_cal_summary(s21_cal_header h[2],s21_cal_disk state[2]){
 FATFS fs;memset(h,0,2*sizeof *h);state[0]=state[1]=S21_CAL_DISK_ERROR;
 if(mount_disk(&fs))for(unsigned b=0;b<2;b++){
  const char *const *bank=b?paths:grid_paths;
  s21_cal_header a[2]={{0}};
  record_state s[2]={inspect(bank,0,&a[0],0,0),inspect(bank,1,&a[1],0,0)};
  int k=latest(s,a);
  if(k>=0){h[b]=a[k];state[b]=S21_CAL_SAVED;}
  else if(s[0]==MISSING&&s[1]==MISSING)state[b]=S21_CAL_NONE;
 }
 f_mount(0,"0:",0);
}
#endif
static bool save_bank(const char *const *bank,s21_cal_header*h,const float t[][2],const float x[][2],bool isolation,void*scratch,uint32_t lo,uint32_t hi,uint16_t n){
 if(!h||!scratch||!grid_ok(lo,hi,n)||!s21_cal_pair_grid_ok(t,x,isolation,n))return false;
 FATFS fs;FIL f;bool ok=false;
 root_nor_workspace(scratch);
 if(!mount_disk(&fs))goto done;
#ifdef SP6VWN_CAL_STORAGE
 if(!grid_dirs(bank[0]))goto done;
#endif
 s21_cal_header a[2]={{0}};record_state s[2]={inspect(bank,0,&a[0],0,0),inspect(bank,1,&a[1],0,0)};
 if(s[0]==IO_ERROR||s[1]==IO_ERROR)goto done;
 int k=latest(s,a),dst=k>=0?1-k:0;
 if(k<0&&s[dst]==FOREIGN)dst=1;
 if(s[dst]==FOREIGN|| (k>=0&&a[k].generation==UINT32_MAX))goto done;
 s21_cal_header b={S21_CAL_MAGIC,bank==paths?1u:2u,k>=0?a[k].generation+1:1,lo,hi,n,isolation?S21_CAL_ISOLIN:0,0};
 uint32_t crc=crc_start(&b);
 for(unsigned i=0;i<n;i++){crc=crc_update(crc,t[i],8);crc=crc_update(crc,x[i],8);}b.crc=~crc;
 if(f_open(&f,bank[dst],FA_WRITE|(s[dst]==MISSING?FA_CREATE_NEW:FA_CREATE_ALWAYS))!=FR_OK)goto done;
 ok=write_exact(&f,&b,sizeof b);
 for(unsigned i=0;i<n&&ok;i++)ok=write_exact(&f,t[i],8)&&write_exact(&f,x[i],8);
 if(f_close(&f)!=FR_OK)ok=false;
 if(ok){s21_cal_header v;ok=inspect(bank,dst,&v,0,0)==VALID&&!memcmp(&v,&b,sizeof b);}
 if(ok)*h=b;
 done:f_mount(0,"0:",0);root_nor_workspace(0);return ok;
}

#ifdef SP6VWN_CAL_STORAGE
bool s21_cal_save_grid(s21_cal_header*h,const float t[][2],const float x[][2],bool isolation,void*scratch,uint32_t lo,uint32_t hi,uint16_t n){
 if(!grid_ok(lo,hi,n))return false;
 char path[2][48];const char *bank[2];grid_bank(path,bank,lo,hi,n);return save_bank(bank,h,t,x,isolation,scratch,lo,hi,n);
}
bool s21_cal_save(s21_cal_header*h,const float t[][2],const float x[][2],bool isolation,void*scratch){return s21_cal_save_grid(h,t,x,isolation,scratch,S21_CAL_LO,S21_CAL_HI,S21_CAL_N);}
#else
bool s21_cal_save(s21_cal_header*h,const float t[][2],const float x[][2],bool isolation,void*scratch){return save_bank(paths,h,t,x,isolation,scratch,S21_CAL_LO,S21_CAL_HI,S21_CAL_N);}
bool s21_cal_save_grid(s21_cal_header*h,const float t[][2],const float x[][2],bool isolation,void*scratch,uint32_t lo,uint32_t hi,uint16_t n){return save_bank(grid_paths,h,t,x,isolation,scratch,lo,hi,n);}
#endif
s21_result s21_cal_correct_point(const s21_cal_header*h,uint32_t lo,uint32_t hi,uint16_t n,uint16_t i,const float t[][2],const float x[][2],s21_complex m,s21_complex*out){if(!h||lo!=h->lo||hi!=h->hi||n!=h->n)return S21_INVALID;return s21_cal_correct_grid_point(h,lo,hi,n,i,t,x,m,out);}
