#include "common.h"
#include "rtc_write.h"

/* Leaf 6: ZGSYNC listening on the claimed port (leaf 5 chose
 * USB-C or K-plug/BT), same protocol/tool as Zegar
 * (zegar-sync.html): host -> ZGSYNC1 YYYY-MM-DD HH:MM:SS\n local
 * time; radio -> ZGSYNC READY every 3 s, then OK/ERR. RX byte
 * counter on screen. EXIT returns to countdown (arg=1) or menu
 * (arg=0), F PL/EN. Needs cap SERIAL. */

static char buf[48];
static uint8_t bn, done, bad;
static uint32_t done_cnt, rx_total, last_ready;

static uint8_t port(void){
    return S.sync_port==1u?APP_SERIAL_USB:APP_SERIAL_KPLUG;
}
static void fmt_dt(char *b,uint32_t cnt){
    uint16_t y; uint8_t m,d; char *o=b;
    date_from_days(cnt/86400u,&y,&m,&d);
    o=put_u32(o,y); *o++='-'; o=put2(o,m); *o++='-'; o=put2(o,d);
    *o++=' '; uint32_t t=cnt%86400u;
    o=put2(o,t/3600u); *o++=':'; o=put2(o,(t/60u)%60u);
    *o++=':'; put2(o,t%60u);
}
static void reply(bool ok,uint32_t cnt){
    char b[40],*o=cat(b,ok?"ZGSYNC OK ":"ZGSYNC ERR");
    if(ok){ fmt_dt(o,cnt); o+=19; }
    *o++='\n'; *o=0;
    A->serial_write(port(),b,(uint16_t)(o-b));
}
static uint32_t parse_line(void){
    static const char tag[]="ZGSYNC1";
    uint8_t i=0;
    while(tag[i]&&buf[i]==tag[i]) i++;
    if(tag[i]) return 0xFFFFFFFFu;
    uint16_t v[6]={0,0,0,0,0,0};
    static const uint8_t nd[6]={4,2,2,2,2,2};
    uint8_t f=0,got=0;
    for(uint8_t j=i;j<bn&&f<6u;j++){
        char c=buf[j];
        if(c<'0'||c>'9') continue;
        v[f]=(uint16_t)(v[f]*10u+(uint8_t)(c-'0'));
        if(++got==nd[f]){ f++; got=0; }
    }
    if(f<6u||v[0]<2025u||v[0]>2099u||v[1]<1u||v[1]>12u||v[2]<1u||
       v[2]>31u||v[3]>23u||v[4]>59u||v[5]>59u) return 0xFFFFFFFFu;
    uint32_t days=days_from_date(v[0],(uint8_t)v[1],(uint8_t)v[2]);
    uint16_t y; uint8_t m,d;
    date_from_days(days,&y,&m,&d);
    if(y!=v[0]||m!=v[1]||d!=v[2]) return 0xFFFFFFFFu;
    return days*86400u+v[3]*3600u+v[4]*60u+v[5];
}
static void feed(const uint8_t *p,uint16_t n){
    rx_total+=n;
    for(uint16_t i=0;i<n;i++){
        char c=(char)p[i];
        if(c=='\n'||c=='\r'){
            if(!bn) continue;
            buf[bn]=0;
            uint32_t cnt=parse_line();
            if(cnt!=0xFFFFFFFFu){
                rtc_set(cnt);
                done=1; bad=0; done_cnt=cnt;
                tone_on(); set_freq(1320u);
                A->delay_ms(120); tone_off();
                reply(true,cnt);
            }else{ bad=1; reply(false,0); }
            bn=0;
        }else if(c>=' '&&c<127&&bn<47u) buf[bn++]=c;
    }
}
static void render(void){
    char b[40],*o;
    A->display_clear();
    A->status_clear(); A->draw_battery();
    tiny_clip(L("SYNCHRONIZACJA","TIME SYNC"),2,1);
    tiny_clip("zylka",104,1);
    A->blit_status();
    uint32_t cnt;
    if(rtc_now(&cnt)){
        o=cat(b,L("Teraz: ","Now:   ")); fmt_dt(o,cnt);
    }else cat(b,L("Teraz: RTC nieustawiony","Now: RTC not set"));
    tiny_clip(b,2,10);
    tiny_clip(S.sync_port==1u?L("Port: USB-C","Port: USB-C")
        :L("Port: BT / CH340 38400","Port: BT / CH340 38400"),2,18);
    tiny_clip("zegar-sync.html ->",2,26);
    o=cat(b,L("Synchronizuj  RX: ","Synchronize  RX: "));
    o=put_u32(o,rx_total); cat(o," B");
    tiny_clip(b,2,34);
    if(done){
        o=cat(b,"OK "); fmt_dt(o,done_cnt); tiny_clip(b,2,42);
    }else tiny_clip(bad?L("BLAD: zla linia czasu","ERROR: bad time line")
        :L("Czekam na czas...","Waiting for time..."),2,42);
    tiny_clip(L("EXIT wstecz  F jezyk","EXIT back  F language"),2,50);
    A->blit_full();
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    wait_release();
    bn=done=bad=0; done_cnt=rx_total=0;
    last_ready=A->ticks_ms();
    render();
    uint8_t prev=APP_KEY_INVALID;
    uint32_t last_sec=0xFFFFFFFFu;
    for(;;){
        uint8_t rx[32];
        uint16_t n=A->serial_read(port(),rx,sizeof(rx));
        if(n){ feed(rx,n); render(); }
        if(!done&&A->ticks_ms()-last_ready>=3000u){
            last_ready=A->ticks_ms();
            A->serial_write(port(),"ZGSYNC READY\n",13);
        }
        uint32_t cnt;
        uint32_t sec=rtc_now(&cnt)?cnt:0xFFFFFFFFu;
        if(sec!=last_sec){ last_sec=sec; render(); }
        uint8_t k=A->get_key();
        if(k==APP_KEY_SAVER||k==APP_KEY_WAKE){
            A->backlight_update(); k=APP_KEY_INVALID;
        }
        if(k==prev){ A->delay_ms(10); continue; }
        prev=k;
        if(k==APP_KEY_EXIT){
            S.mode=S.arg==1u?M_COUNT:M_MENU; return;
        }
        if(k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now(); render(); }
    }
}
