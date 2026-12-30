#include "common.h"

/* Menu leaf: title, key list, live RTC time-to-midnight line. */
static void draw(void){
    A->display_clear();
    A->status_clear(); A->draw_battery();
    A->print_tiny(L("SYLWESTER","NEW YEAR"),2,1,true,true);
    A->blit_status();
    stars(36);
    /* moon: filled disc minus offset disc */
    for(int16_t y=12;y<26;y++)for(int16_t x=110;x<125;x++){
        int16_t dx=(int16_t)(x-117), dy=(int16_t)(y-18);
        int16_t ex=(int16_t)(x-121);
        if(dx*dx+dy*dy<=36 && ex*ex+dy*dy>30) px(x,y,true);
    }
    bold_c(L("SYLWESTER","NEW YEAR"),0);
    tiny_c(L("autor: zylka  F:PL/EN","author: zylka  F:PL/EN"),10);
    tiny_clip(L("MENU odliczanie 10..0","MENU countdown 10..0"),4,16);
    tiny_clip(L("5    odliczanie (RTC)",
                "5    countdown (RTC)"),4,22);
    tiny_clip(L("6 ustaw czas  7 sync","6 set time    7 sync"),4,28);
    tiny_clip(L("* fajerw. PTT/<> toast","* firew. PTT/<> toast"),4,34);
    tiny_clip(L("1/2/3 melodia EXIT koniec",
                "1/2/3 tune    EXIT quit"),4,40);
    /* skyline */
    static const uint8_t H[16]={2,3,1,3,2,1,2,3,2,3,1,2,3,2,2,1};
    for(uint8_t i=0;i<16u;i++)
        fill_rect((int16_t)(i*8), (int16_t)(49-H[i]),
                  (int16_t)(i*8+6), 48, true);
    uint32_t cnt;
    char b[40],*o=b;
    if(rtc_now(&cnt)){
        uint16_t y; uint8_t m,d;
        date_from_days(cnt/86400u,&y,&m,&d);
        uint32_t target=days_from_date((uint16_t)(y+1u),1,1)*86400u;
        uint32_t rem=target-cnt;
        o=cat(o,L("do polnocy ","to midnight "));
        o=put_u32(o,rem/86400u); o=cat(o,"d ");
        o=put2(o,(rem/3600u)%24u); *o++=':';
        o=put2(o,(rem/60u)%60u); *o++=':';
        put2(o,rem%60u);
    }else{
        cat(o,L("RTC nieustawiony: 6 lub 7",
                "RTC not set: press 6 or 7"));
    }
    fill_rect(0,49,127,55,false);
    tiny_c(b,50);
    A->blit_full();
}

/* seconds to New Year midnight, 0 if RTC unset/past */
static uint32_t rem_midnight(void){
    uint32_t cnt;
    if(!rtc_now(&cnt)) return 0;
    uint16_t y; uint8_t m,d;
    date_from_days(cnt/86400u,&y,&m,&d);
    uint32_t target=days_from_date((uint16_t)(y+1u),1,1)*86400u;
    return target>cnt?target-cnt:0;
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    uint8_t prev=APP_KEY_INVALID;
    uint32_t last_rem=0xFFFFFFFFu;
    draw();
    uint32_t next=A->ticks_ms();   /* check auto-start at once */
    for(;;){
        uint8_t k=A->get_key();
        if(k==APP_KEY_SAVER||k==APP_KEY_WAKE){
            A->backlight_update(); k=APP_KEY_INVALID;
        }
        if(k!=APP_KEY_INVALID&&k!=prev){
            prev=k;
            if(k==APP_KEY_EXIT){ S.mode=M_QUIT; return; }
            if(k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now(); draw(); continue; }
            if(k==APP_KEY_MENU){ S.arg=0; S.mode=M_COUNT; return; }
            if(k==APP_KEY_5){ S.arg=1; S.mode=M_COUNT; return; }
            if(k==APP_KEY_6){ S.arg=0; S.edit_sub=0; S.mode=M_EDIT; return; }
            if(k==APP_KEY_7){ S.arg=0; S.mode=M_SYNC; return; }
            if(k==APP_KEY_STAR){ S.mode=M_FIRE; return; }
            if(k==APP_KEY_PTT){
                S.toast=(uint8_t)(A->rand32()%NTOAST);
                S.arg=1; S.mode=M_TOAST; return; }
            if(k==APP_KEY_UP||k==APP_KEY_DOWN){
                S.arg=0; S.mode=M_TOAST; return; }
            if(k>=APP_KEY_1&&k<=APP_KEY_3){
                S.tune=(uint8_t)(k-APP_KEY_1); cfg_save_now();
                S.mode=M_FIRE; return; }
        }
        if(k==APP_KEY_INVALID) prev=APP_KEY_INVALID;
        if((int32_t)(A->ticks_ms()-next)>=0){
            next=A->ticks_ms()+250u;
            uint32_t rem=rem_midnight();
            if(rem>10u) S.auto_sup=0;
            /* 10 s before midnight: auto countdown+melody+anim,
             * even if the user just sits in the menu */
            if(rem>=1u&&rem<=10u&&!S.auto_sup){
                S.arg=1; S.mode=M_COUNT; return;
            }
            if(rem!=last_rem){ last_rem=rem; draw(); }
        }
        A->delay_ms(15);
    }
}
