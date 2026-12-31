#include "common.h"

/* Countdown leaf: arg 0 = classic 10..0, arg 1 = wait for real
 * New Year midnight from the RTC, then fireworks. Default wait
 * screen (v2.3): one line dd hh:mm:ss, leading zero groups and
 * the first field's leading zero omitted (1 4:15:23, then
 * 23:59:59, 9:59:59, 59:59); segment font sized to the largest
 * that fits 124 px, so it grows as the text shortens. Key 5
 * toggles to/from the expanded detail screen
 * (days + HH:MM:SS, total seconds, now, target, progress bar).
 * Keys: 5 huge/detail, 6 set time/date, 7 ZGSYNC sync, F PL/EN,
 * EXIT/MENU menu. Last 10 s big digits + beeps. */

/* 7-segment big digit (segments as filled bars, all clipped) */
static void big_digit_w(uint8_t d,int x,int y,int w,int h,int t){
    static const uint8_t SEG[10]=
        {0x7E,0x30,0x6D,0x79,0x33,0x5B,0x5F,0x70,0x7F,0x7B};
    const int hm=h/2;
    int R[7][4]={
        {0,0,w,t},{w-t,0,w,hm},{w-t,hm,w,h},
        {0,h-t,w,h},{0,hm,t,h},{0,0,t,hm},
        {0,hm-t/2,w,hm+t/2}};
    for(uint8_t i=0;i<7u;i++)
        if(SEG[d%10u]&(0x40u>>i))
            fill_rect(x+R[i][0],y+R[i][1],x+R[i][2],y+R[i][3],true);
}
/* Delay in slices; returns a key only on its fresh press edge,
 * INVALID if none. get_key() is raw polling (held key code, or
 * INVALID): there are no press/release/repeat events in the API,
 * so the previous polled code is latched here across calls.
 * Holding 5 (or F) therefore toggles exactly once; the next
 * toggle needs a release (INVALID seen) and a new press. */
static uint8_t nap_key(uint32_t ms){
    static uint8_t prev;        /* leaf reload re-inits to 0 */
    while(ms){
        uint8_t k=A->get_key();
        if(k>=APP_KEY_SAVER) A->backlight_update();
        else{
            uint8_t p=prev; prev=k;
            /* EXIT/MENU/5/6/7/F = bits 13/10/5/6/7/15 */
            if(k!=p&&k<16u&&((0xA4E0u>>k)&1u)) return k;
        }
        uint32_t step=ms>20u?20u:ms;
        A->delay_ms(step);
        ms-=step;
    }
    return APP_KEY_INVALID;
}
static bool nap(uint32_t ms){ return nap_key(ms)!=APP_KEY_INVALID; }
/* big digit + animated spark ring (phase 0..3) + stars */
static void show_num(uint8_t n,uint8_t phase){
    A->display_clear();
    stars(24);
    for(uint8_t i=0;i<16u;i++){
        int16_t a=(int16_t)((i<<2)+(phase<<1));
        int16_t r=(int16_t)(46+(((i+phase)&3u)<<2));
        px((int16_t)(64+((cs(a)*r)>>7)),
           (int16_t)(28+((sn(a)*24)>>7)),true);
    }
    if(n>=10u){
        big_digit_w(1,30,6,28,44,6);
        big_digit_w(0,66,6,28,44,6);
    }else{
        big_digit_w(n,50,6,28,44,6);
    }
    A->blit_full();
}
/* dd hh:mm:ss, no leading zeros: zero day/hour/minute groups
 * drop out entirely, the first shown field has no leading zero,
 * later fields stay two digits so the line does not jump every
 * 10 s (1 4:15:23 -> 23:59:59 -> 9:59:59 -> 59:59 -> 9:59).
 * Largest segment font that fits 124 px wide (digit aspect
 * 7:11, height capped by the 56 px framebuffer): the shorter
 * the text, the bigger the digits. */
static int adv_of(char c,int w,int gap){
    if(c==':') return w/4+gap;
    return w+gap;   /* digit, and space = blank digit cell */
}
static void show_fit(uint32_t rem){
    uint32_t days=rem/86400u, hh=(rem/3600u)%24u;
    uint32_t mm=(rem/60u)%60u, ss=rem%60u;
    char b[16],*o=b;
    if(days){ o=put_u32(o,days); *o++=' '; o=put_u32(o,hh); }
    else if(hh) o=put_u32(o,hh);
    else if(mm) o=put_u32(o,mm);
    if(days||hh){ *o++=':'; o=put2(o,mm); }
    if(days||hh||mm){ *o++=':'; o=put2(o,ss); }
    else o=put_u32(o,ss);
    *o=0;
    int w,gap,total;
    for(w=33;;w--){            /* largest digit width that fits */
        gap=w/8<2?2:w/8;
        total=-gap;
        for(char *p=b;*p;p++) total+=adv_of(*p,w,gap);
        if(total<=124)break;
    }
    int h=w*11/7, t=w/5+1;
    int x=(128-total)/2, y=(56-h)/2;
    A->display_clear();
    for(char *p=b;*p;p++){
        if(*p>='0'&&*p<='9')
            big_digit_w((uint8_t)(*p-'0'),x,y,w,h,t);
        else if(*p==':'){
            int c=w/4;
            for(int i=1;i<3;i++)
                fill_rect(x,y+i*h/3,x+c-1,y+i*h/3+t-1,true);
        }
        x+=adv_of(*p,w,gap);
    }
    A->blit_full();
}
/* last-10s show: rising melody note per second (10 = C5 ...
 * 1 = G6, 0 = long A6) + 4 animation frames + LED strobe.
 * Returns true if a key aborted. ~800 ms; caller polls RTC. */
static bool show10(uint8_t n){
    static const uint8_t MEL[11]=   /* Hz/16, index = seconds */
        {110,98,82,73,65,62,55,49,41,37,33};
    A->led(n%2u==0u);
    tone_on(); set_freq((uint16_t)(MEL[n<=10u?n:10u]*16u));
    for(uint8_t ph=0;ph<4u;ph++){
        show_num(n,ph);
        if(ph==1u) tone_off();      /* note ~200 ms */
        if(nap(200u)){ tone_off(); A->led(false); return true; }
    }
    return false;
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    wait_release();
    if(S.arg==0u){
        for(int8_t n=10;n>=0;n--){
            if(show10((uint8_t)n)){
                S.mode=M_MENU; return; }
            if(n>0&&nap(200u)){ A->led(false);
                S.mode=M_MENU; return; }
        }
        A->led(false);
        S.mode=M_FIRE;
        return;
    }
    /* midnight wait */
    uint32_t cnt;
    if(!rtc_now(&cnt)){
        A->display_clear();
        bold_c(L("RTC NIEUSTAWIONY","RTC NOT SET"),0);
        tiny_c(L("6 ustaw czas","6 set time"),18);
        tiny_c(L("7 sync ZGSYNC","7 ZGSYNC sync"),26);
        tiny_c(L("(zegar-sync.html)","(zegar-sync.html)"),34);
        tiny_c("EXIT/MENU menu",46);
        A->blit_full();
        for(;;){
            uint8_t k=key_edge();
            if(k==APP_KEY_6){ S.arg=1; S.edit_sub=0; S.mode=M_EDIT; return; }
            if(k==APP_KEY_7){ S.arg=1; S.mode=M_SYNC; return; }
            if(k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now();
                              S.mode=M_COUNT; return; }
            S.mode=M_MENU; return;
        }
    }
    uint16_t y; uint8_t m,d;
    date_from_days(cnt/86400u,&y,&m,&d);
    uint32_t target=days_from_date((uint16_t)(y+1u),1,1)*86400u;
    uint32_t last_rem=0xFFFFFFFFu;
    bool huge=true;             /* 5 toggles fit digits/detail */
    for(;;){
        if(!rtc_now(&cnt)){ S.mode=M_MENU; return; }
        if(cnt>=target){            /* midnight! */
            (void)show10(0);
            S.mode=M_FIRE;          /* melody + fireworks ~32 s */
            return;
        }
        uint32_t rem=target-cnt;
        if(rem!=last_rem){
            last_rem=rem;
            if(rem<=10u){
                /* auto last-10s: melody + animation, then fire */
                if(show10((uint8_t)rem)){
                    S.auto_sup=1;   /* menu must not re-trigger */
                    S.mode=M_MENU; return; }
            }else if(huge){
                show_fit(rem);
            }else{
                date_from_days(cnt/86400u,&y,&m,&d);
                A->display_clear();
                bold_c(L("DO NOWEGO ROKU","TO NEW YEAR"),0);
                char b[32],*o=b;
                o=put_u32(o,rem/86400u);
                o=cat(o,L("d ","d "));
                o=put2(o,(rem/3600u)%24u); *o++=':';
                o=put2(o,(rem/60u)%60u); *o++=':';
                put2(o,rem%60u);
                bold_c(b,1);
                o=b; o=cat(o,L("razem ","total "));
                o=put_u32(o,rem); cat(o," s");
                tiny_c(b,18);
                char b2[40],*p=b2;
                p=cat(p,L("teraz ","now "));
                p=put2(p,d); *p++='.';
                p=put2(p,m); *p++='.';
                p=put_u32(p,y); *p++=' ';
                uint32_t tod=cnt%86400u;
                p=put2(p,tod/3600u); *p++=':';
                p=put2(p,(tod/60u)%60u); *p++=':';
                put2(p,tod%60u);
                tiny_c(b2,25);
                p=b2; p=cat(p,L("cel 01.01.","target 01.01."));
                p=put_u32(p,(uint32_t)y+1u); cat(p," 00:00");
                tiny_c(b2,32);
                /* progress: last day, or whole year if >1 day left */
                uint32_t span=rem>86400u
                    ? target-days_from_date(y,1,1)*86400u : 86400u;
                uint32_t done=span-rem;
                uint32_t pct=span?(done*100u)/span:100u;
                fill_rect(4,39,123,42,true);
                fill_rect(5,40,122,41,false);
                uint32_t w=span?(done*118u)/span:118u;
                if(w) fill_rect(5,40,(int16_t)(4u+w),41,true);
                o=b; o=cat(o,rem>86400u?L("rok ","year ")
                                        :L("ostatni dzien ","last day "));
                o=put_u32(o,pct); cat(o,"%");
                tiny_c(b,44);
                tiny_c(L("5 napis 6/7 czas sync","5 text 6/7 time sync"),50);
                A->blit_full();
            }
        }
        uint8_t k=nap_key(60u);
        if(k==APP_KEY_5&&rem>10u){ huge=!huge;
            last_rem=0xFFFFFFFFu; continue; }
        if(k==APP_KEY_6){ A->led(false); S.arg=1; S.edit_sub=0;
                          S.mode=M_EDIT; return; }
        if(k==APP_KEY_7){ A->led(false); S.arg=1;
                          S.mode=M_SYNC; return; }
        if(k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now();
                          last_rem=0xFFFFFFFFu; continue; }
        if(k!=APP_KEY_INVALID){ A->led(false);
            if(rem<=10u) S.auto_sup=1;
            S.mode=M_MENU; return; }
    }
}
