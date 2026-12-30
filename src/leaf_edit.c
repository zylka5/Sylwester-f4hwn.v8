#include "common.h"
#include "rtc_write.h"

/* Leaf 4: set RTC time then date by hand (same RTC/Zegar epoch
 * 2025-01-01; prescaler/PRL shadow kept, see rtc_write.h).
 * Digits type GG:MM:SS, MENU saves time and moves to DD.MM.RR,
 * MENU again saves date and returns to the countdown (arg=1) or
 * menu (arg=0). EXIT backs out without saving the current screen
 * (an already saved time stays saved). F PL/EN. Invalid values
 * beep and refill. When the RTC was never set, fields prefill
 * 12:00:00 / 31.12.2026 so only corrections are needed. */

static void seg_digit(uint8_t d,int16_t x,int16_t y){
    static const uint8_t SEG[10]=
        {0x7E,0x30,0x6D,0x79,0x33,0x5B,0x5F,0x70,0x7F,0x7B};
    int16_t R[7][4]={{0,0,14,3},{11,0,14,10},{11,10,14,20},
        {0,17,14,20},{0,10,3,20},{0,0,3,10},{0,9,14,11}};
    for(uint8_t i=0;i<7u;i++)
        if(SEG[d%10u]&(0x40u>>i))
            fill_rect((int16_t)(x+R[i][0]),(int16_t)(y+R[i][1]),
                      (int16_t)(x+R[i][2]),(int16_t)(y+R[i][3]),true);
}
static void prefill(void){
    uint32_t cnt; S.edit_n=0;
    uint32_t v[3];
    if(S.edit_sub==0u){
        uint32_t tod=rtc_now(&cnt)?cnt%86400u:12u*3600u;
        v[0]=tod/3600u; v[1]=(tod/60u)%60u; v[2]=tod%60u;
    }else{
        uint16_t y=2026; uint8_t mo=12,d=31;
        if(rtc_now(&cnt)) date_from_days(cnt/86400u,&y,&mo,&d);
        v[0]=d; v[1]=mo; v[2]=(uint32_t)(y-2000u);
    }
    for(uint8_t i=0;i<3u;i++){
        S.edit[2u*i]=(uint8_t)(v[i]/10u);
        S.edit[2u*i+1u]=(uint8_t)(v[i]%10u);
    }
}
static void render(void){
    A->display_clear();
    A->status_clear(); A->draw_battery();
    tiny_clip(L("SYLWESTER","NEW YEAR"),2,1);
    tiny_clip("zylka",104,1);
    A->blit_status();
    bold_c(S.edit_sub==0u?L("USTAW CZAS","SET TIME")
                          :L("USTAW DATE","SET DATE"),0);
    tiny_c(S.edit_sub==0u?"GG:MM:SS":"DD.MM.RR",10);
    int16_t x=8;
    for(uint8_t i=0;i<6u;i++){
        if(i&&!(i&1u)){
            fill_rect((int16_t)(x+2),27,(int16_t)(x+5),30,true);
            x=(int16_t)(x+8);
        }
        seg_digit(S.edit[i],x,17);
        if(i==S.edit_n)
            fill_rect(x,39,(int16_t)(x+14),40,true);
        x=(int16_t)(x+16);
    }
    tiny_c(L("cyfry wpisuja wartosc","digits type the value"),43);
    tiny_c(L("MENU zapisz  EXIT wstecz","MENU save  EXIT back"),50);
    A->blit_full();
}
static bool confirm(void){
    uint32_t cnt,base;
    bool have=rtc_now(&cnt);
    uint32_t a=S.edit[0]*10u+S.edit[1], b=S.edit[2]*10u+S.edit[3];
    uint32_t c=S.edit[4]*10u+S.edit[5];
    if(S.edit_sub==0u){
        if(a>=24u||b>=60u||c>=60u) return false;
        base=have?(cnt/86400u)*86400u
                 :days_from_date(2026,12,31)*86400u;
        rtc_set(base+a*3600u+b*60u+c);
    }else{
        uint32_t y=2000u+c;
        if(a<1u||a>31u||b<1u||b>12u||y<2025u||y>2099u) return false;
        uint32_t days=days_from_date((uint16_t)y,(uint8_t)b,(uint8_t)a);
        uint16_t yy; uint8_t mm,dd;
        date_from_days(days,&yy,&mm,&dd);
        if(yy!=y||mm!=b||dd!=a) return false;   /* e.g. 31.02 */
        rtc_set(days*86400u+(have?cnt%86400u:12u*3600u));
    }
    return true;
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    wait_release();
    prefill();
    render();
    uint8_t prev=APP_KEY_INVALID;
    for(;;){
        uint8_t k=A->get_key();
        if(k==APP_KEY_SAVER||k==APP_KEY_WAKE){
            A->backlight_update(); k=APP_KEY_INVALID;
        }
        if(k==prev){ A->delay_ms(15); continue; }
        prev=k;
        if(k==APP_KEY_INVALID) continue;
        if(k==APP_KEY_EXIT){
            S.mode=S.arg==1u?M_COUNT:M_MENU; return;
        }
        if(k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now(); render(); continue; }
        if(k<=APP_KEY_9){
            if(S.edit_n>=6u) S.edit_n=0;
            S.edit[S.edit_n++]=(uint8_t)k;
            render(); continue;
        }
        if(k==APP_KEY_MENU){
            if(!confirm()){
                tone_on(); set_freq(220u);
                A->delay_ms(200); tone_off();
                prefill(); render(); continue;
            }
            if(S.edit_sub==0u){
                S.edit_sub=1; prefill(); render(); continue;
            }
            S.edit_sub=0;
            S.mode=S.arg==1u?M_COUNT:M_MENU; return;
        }
    }
}
