#include "common.h"

const app_api_t *A;
state_t S;

#define REG32(a) (*(volatile uint32_t *)(a))
#define RCC_APBENR1 REG32(0x4002103Cu)
#define RCC_BDCR    REG32(0x4002105Cu)
#define PWR_CR1     REG32(0x40007000u)
#define RTC_CNTH    REG32(0x40002818u)
#define RTC_CNTL    REG32(0x4000281Cu)
#define REG_TX_MUTE 0x50u
#define REG_TONE1   0x71u
#define TONE_MUTE   0xBB18u
#define TONE_ON     0x3B18u

void *memcpy(void *d, const void *s, unsigned n){
    uint8_t *dd=d; const uint8_t *ss=s;
    while(n--)*dd++=*ss++;
    return d; }
void *memset(void *d, int v, unsigned n){
    uint8_t *dd=d; while(n--)*dd++=(uint8_t)v; return d; }
uint64_t __aeabi_uidivmod(uint32_t n, uint32_t d){ return A->uidivmod(n,d); }
uint64_t __aeabi_idivmod(int32_t n, int32_t d){ return A->idivmod(n,d); }
uint32_t __aeabi_uidiv(uint32_t n, uint32_t d){
    return (uint32_t)A->uidivmod(n,d); }
int32_t __aeabi_idiv(int32_t n, int32_t d){
    return (int32_t)A->idivmod(n,d); }

uint8_t slen(const char *s){ uint8_t n=0; while(s[n])n++; return n; }
char *cat(char *o, const char *s){ while(*s)*o++=*s++; *o=0; return o; }
char *put_u32(char *o, uint32_t v){ return A->append_u32(o,v); }
char *put2(char *o, uint32_t v){
    *o++=(char)('0'+(v/10u)%10u); *o++=(char)('0'+v%10u); *o=0; return o; }

/* print_tiny has NO bounds check in firmware: clip to 128 px here.
 * Tiny glyphs are 4 px wide; skip chars left of screen, truncate
 * right, y must stay in the 7 framebuffer pages (0..55). */
void tiny_clip(const char *s, int16_t x, int16_t y){
    if(y<0||y>55)return;
    char buf[34]; uint8_t n=slen(s); if(n>33)n=33;
    for(uint8_t i=0;i<n;i++)buf[i]=s[i];
    buf[n]=0;
    int16_t skip=0; while(x+skip*4<0)skip++;
    if(skip>=n)return;
    int16_t room=(int16_t)((128-(x+skip*4))/4);
    if(room<=0)return;
    if(skip+room<n)buf[skip+room]=0;
    A->print_tiny(buf+skip,(uint8_t)(x+skip*4),(uint8_t)y,false,true);
}
void tiny_c(const char *s, int16_t y){
    tiny_clip(s,(int16_t)(64-2*(int16_t)slen(s)),y); }
/* print_bold has NO bounds check either (Demo v2.0 hung the radio
 * with captions past x=128): bold glyphs are 7 px, so 18 chars =
 * 126 px is the hard limit. Copy + truncate, lines 0..6 only. */
void bold_c(const char *s, uint8_t line){
    if(line>6u)return;
    char buf[19]; uint8_t n=slen(s); if(n>18u)n=18u;
    for(uint8_t i=0;i<n;i++)buf[i]=s[i];
    buf[n]=0;
    A->print_bold(buf,0,127,line);
}
void px(int16_t x, int16_t y, bool black){
    if(x<0||x>127||y<0||y>55)return;
    uint8_t m=(uint8_t)(1u<<(y&7));
    if(black)A->fb[y>>3][x]|=m; else A->fb[y>>3][x]&=(uint8_t)~m;
}
/* True fill: firmware draw_rect is outline-only. Clipped to 128x56. */
void fill_rect(int16_t x1,int16_t y1,int16_t x2,int16_t y2,bool black){
    if(x1<0)x1=0;
    if(y1<0)y1=0;
    if(x2>127)x2=127;
    if(y2>55)y2=55;
    for(int16_t y=y1;y<=y2;y++)A->draw_line(A->fb,x1,y,x2,y,black);
}
void stars(uint8_t n){
    uint32_t r=0x5EED1234u;
    for(uint8_t i=0;i<n;i++){
        r=r*1664525u+1013904223u;
        px((int16_t)((r>>16)%128u),(int16_t)((r>>24)%48u),true);
    }
}
static const int8_t SIN[17]={0,12,25,37,49,60,71,81,90,98,106,112,117,122,125,126,127};
int8_t sn(int16_t i){ i&=63;
    int8_t v=SIN[i<32?(i<16?i:32-i):(i<48?i-32:64-i)];
    return i<32?v:(int8_t)-v; }
int8_t cs(int16_t i){ return sn((int16_t)(i+16)); }

/* ---- BK4819 tone generator (as Szopka/Koleda, gain MAX) ---- */
void set_freq(uint16_t f){ A->bk_write(REG_TONE1,(uint16_t)((f*661u)>>6)); }
void tone_on(void){ A->bk_write(REG_TX_MUTE,TONE_ON); }
void tone_off(void){ set_freq(0); A->bk_write(REG_TX_MUTE,TONE_MUTE); }

void cfg_save_now(void){
    uint8_t c[5]={'S','Y',S.lang,S.tune,S.sync_pref};
    A->cfg_save(c,5);
}
void wait_release(void){
    while(A->get_key()!=APP_KEY_INVALID) A->delay_ms(5); }
uint8_t key_edge(void){
    wait_release();
    for(;;){
        uint8_t k=A->get_key();
        if(k==APP_KEY_SAVER||k==APP_KEY_WAKE){
            A->backlight_update(); A->delay_ms(10); continue; }
        if(k!=APP_KEY_INVALID) return k;
        A->delay_ms(15);
    }
}

/* ---- read-only RTC: same registers/clock enables as Zegar v3.5,
 * but no writes to CNT/PRL/BDCR, so a wrong guess cannot disturb
 * the clock Zegar keeps. ---- */
bool rtc_now(uint32_t *cnt){
    RCC_APBENR1|=(1u<<28)|(1u<<10);       /* PWREN + RTCAPBEN */
    PWR_CR1|=(1u<<8);                     /* DBP */
    if(!((RCC_BDCR&0x8000u)&&((RCC_BDCR>>8)&3u)==2u))
        return false;                     /* RTC off / not on LSI */
    uint32_t hi,lo;
    do{ hi=RTC_CNTH&0xFFFFu; lo=RTC_CNTL&0xFFFFu; }
    while(hi!=(RTC_CNTH&0xFFFFu));
    *cnt=(hi<<16)|lo;
    /* plausible only if Zegar set it: 2025-06-01 .. 2035-01-01 */
    return *cnt>=151u*86400u && *cnt<3653u*86400u;
}
static bool leap(uint16_t y){ return (y&3u)==0u; }  /* ok 2025-2099 */
static const uint8_t MDAYS[12]={31,28,31,30,31,30,31,31,30,31,30,31};
void date_from_days(uint32_t days, uint16_t *y, uint8_t *m, uint8_t *d){
    uint16_t yy=2025;
    for(;;){ uint32_t yd=leap(yy)?366u:365u;
        if(days<yd)break;
        days-=yd; yy++; }
    uint8_t mm=0;
    for(;;){ uint32_t md=MDAYS[mm]+(mm==1u&&leap(yy)?1u:0u);
        if(days<md)break;
        days-=md; mm++; }
    *y=yy; *m=(uint8_t)(mm+1u); *d=(uint8_t)(days+1u);
}
uint32_t days_from_date(uint16_t y, uint8_t m, uint8_t d){
    uint32_t days=0;
    for(uint16_t yy=2025;yy<y;yy++) days+=leap(yy)?366u:365u;
    for(uint8_t mm=1;mm<m;mm++)
        days+=MDAYS[mm-1u]+(mm==2u&&leap(y)?1u:0u);
    return days+d-1u;
}

/* helpers the leaves call: keep them past --gc-sections */
static const void *const keep[] __attribute__((used,section(".data.keep"))) = {
    (const void*)slen,(const void*)tiny_clip,(const void*)tiny_c,
    (const void*)bold_c,(const void*)cat,(const void*)put_u32,
    (const void*)put2,(const void*)px,(const void*)fill_rect,
    (const void*)stars,(const void*)sn,(const void*)cs,
    (const void*)set_freq,(const void*)tone_on,(const void*)tone_off,
    (const void*)cfg_save_now,(const void*)wait_release,
    (const void*)key_edge,(const void*)rtc_now,
    (const void*)date_from_days,(const void*)days_from_date,
    (const void*)memcpy,(const void*)memset,
    (const void*)__aeabi_uidivmod,(const void*)__aeabi_idivmod,
    (const void*)__aeabi_uidiv,(const void*)__aeabi_idiv,
    (const void*)&A,(const void*)&S,
};

typedef void (*leaf_fn)(void);
#define LEAF_ENTRY ((leaf_fn)(0x20000280u+0x680u+1u))

__attribute__((section(".text.entry"),used))
void app_main(const app_api_t *api){
    A=api;
    memset(&S,0,sizeof(S));
    S.mode=M_MENU;
    uint8_t c[5]={0,0,0,0,0}; A->cfg_load(c,5);
    if(c[0]=='S'&&c[1]=='Y'){
        S.lang=c[2]&1u;
        if(c[3]<NTUNE) S.tune=c[3];
        S.sync_pref=c[4]&1u;   /* old 4-byte cfg reads 0 = K-plug */
    }
    A->prepare_tone();
    A->bk_write(0x70u,0xFF00u);  /* tone1 on, gain 127/127 MAX */
    set_freq(0);
    A->audio_path(true);
    A->backlight_on();
    while(S.mode!=M_QUIT){
        if(!A->leaf_load(S.mode)) break;
        LEAF_ENTRY();
    }
    cfg_save_now();
    A->led(false);
    tone_off();
    A->bk_write(0x70u,0u);
    A->audio_path(false);
    A->tones_off_rx();
}
