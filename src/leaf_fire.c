#include "common.h"

/* Fireworks leaf: 88 particles, rockets with trails, 3 burst
 * shapes (sphere / ring / willow), star field, LED
 * strobe, 3 tunes cycling. ~32 s show with a finale; PTT = extra
 * salvo, 1/2/3 = tune, F = PL/EN, EXIT/MENU = stop.
 * Tunes packed one byte per note: freq-index<<4 | duration-code. */
#define NPART 88
static int16_t px_[NPART], py_[NPART];       /* x8 fixed point */
static int8_t  vx_[NPART], vy_[NPART];
static uint8_t lk_[NPART];                   /* kind<<6 | life(<=63) */
enum { K_SPARK, K_WILLOW, K_ROCKET, K_FOUNT };
#define LIFE(i) (lk_[i]&63u)
#define KIND(i) (lk_[i]>>6)

static const uint16_t FREQS[11]={0,262,294,330,349,392,440,523,587,659,784};
static const uint8_t DURS[7]={3,4,6,8,9,12,16};
static const uint8_t TUNE0 /* fanfare + Auld Lang Syne */[]={113,113,113,147,165,1,82,114,114,114,146,130,114,130,146,114,114,146,130,117,1,82,114,114,114,146,130,114,130,146,114,114,130,118,3};
static const uint8_t TUNE1 /* Sto lat */[]={82,50,50,66,34,34,18,50,85,1,82,50,50,66,34,34,18,50,21,1,81,81,97,81,65,49,34,50,69,1,81,81,97,81,65,49,34,18,22,3};
static const uint8_t TUNE2 /* Ode to Joy */[]={50,50,66,82,82,66,50,34,18,18,34,50,52,32,37,50,50,66,82,82,66,50,34,18,18,34,50,36,16,21,3};
static const uint8_t *const TUNES[NTUNE]={TUNE0,TUNE1,TUNE2};
static const uint8_t TUNELEN[NTUNE]={sizeof(TUNE0),sizeof(TUNE1),sizeof(TUNE2)};

static void spawn(int16_t x,int16_t y,int8_t vx,int8_t vy,
                  uint8_t life,uint8_t kind){
    for(uint8_t i=0;i<NPART;i++) if(!LIFE(i)){
        px_[i]=x; py_[i]=y; vx_[i]=vx; vy_[i]=vy;
        lk_[i]=(uint8_t)((kind<<6)|(life>63u?63u:life));
        return;
    }
}
static void burst(int16_t cx,int16_t cy,uint8_t type){
    uint8_t n=(uint8_t)(24u+A->rand32()%13u);
    uint8_t base=(uint8_t)(A->rand32()&63u);
    for(uint8_t j=0;j<n;j++){
        int16_t a=(int16_t)(base+(j*64u)/n);
        int16_t sp; uint8_t life,kind=K_SPARK;
        if(type==1u){ sp=30; life=22; }                    /* ring */
        else if(type==2u){ sp=(int16_t)(11u+A->rand32()%11u);
                           life=(uint8_t)(42u+A->rand32()%22u);
                           kind=K_WILLOW; }                /* willow */
        else{ sp=(int16_t)(16u+A->rand32()%19u);
              life=(uint8_t)(18u+A->rand32()%16u); }       /* sphere */
        spawn(cx,cy,(int8_t)(cs(a)*sp/127),(int8_t)(sn(a)*sp/127),
              life,kind);
    }
}
static void rocket(void){
    spawn((int16_t)((18u+A->rand32()%92u)<<3),(int16_t)(55<<3),
          (int8_t)((int32_t)(A->rand32()%9u)-4),
          (int8_t)(-(int16_t)(36u+A->rand32()%12u)),60,K_ROCKET);
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    for(uint8_t i=0;i<NPART;i++) lk_[i]=0;
    uint16_t year=0;
    uint32_t cnt;
    if(rtc_now(&cnt)){
        uint8_t m,d; date_from_days(cnt/86400u,&year,&m,&d);
        if(m==12u) year++;
    }
    uint8_t tune=S.tune<NTUNE?S.tune:0;
    uint8_t note=0,note_left=0,prev=APP_KEY_INVALID;
    tone_on();
    for(uint16_t frame=0;frame<640u;frame++){          /* ~32 s */
        bool finale=frame>=560u;
        if(frame%(finale?7u:21u)==0u) rocket();
        if(note_left==0u){
            if(note>=TUNELEN[tune]){                   /* next tune */
                tune=(uint8_t)((tune+1u)%NTUNE); note=0; }
            uint8_t p=TUNES[tune][note++];
            set_freq(FREQS[p>>4]);
            note_left=DURS[p&15u];
        }
        if(note_left) note_left--;
        A->led(finale?(frame&1u)==0u:(frame&3u)<2u);
        A->display_clear();
        stars(30);
        if((frame/80u)%2u==0u)
            bold_c(L("SZCZESLIWEGO","HAPPY"),0);
        else if(year){
            char b[20],*o=b;
            o=cat(o,L("NOWEGO ROKU ","NEW YEAR "));
            put_u32(o,year);
            bold_c(b,0);
        }else
            bold_c(L("NOWEGO ROKU!","NEW YEAR!"),0);
        for(uint8_t i=0;i<NPART;i++){
            if(!LIFE(i)) continue;
            lk_[i]--;
            px_[i]=(int16_t)(px_[i]+vx_[i]);
            py_[i]=(int16_t)(py_[i]+vy_[i]);
            if(KIND(i)==K_ROCKET){
                if(frame&1u)                           /* trail */
                    spawn(px_[i],py_[i],0,4,7,K_SPARK);
                vy_[i]=(int8_t)(vy_[i]+2);
                if(vy_[i]>-13||py_[i]<(10<<3)||LIFE(i)==0u){
                    burst(px_[i],py_[i],(uint8_t)(A->rand32()%3u));
                    lk_[i]=0;
                    continue;
                }
            }else{
                if(KIND(i)==K_WILLOW){
                    if((frame&3u)==0u&&vy_[i]<11) vy_[i]++;
                }else if(vy_[i]<34) vy_[i]++;
                if((frame&3u)==0u&&vx_[i])
                    vx_[i]=(int8_t)(vx_[i]+(vx_[i]>0?-1:1));
            }
            int16_t X=(int16_t)(px_[i]>>3), Y=(int16_t)(py_[i]>>3);
            if(X<0||X>127||Y>55){ lk_[i]=0; continue; }
            if(Y>=8){
                if(LIFE(i)>10u) fill_rect(X,Y,(int16_t)(X+1),
                                          (int16_t)(Y+1),true);
                else px(X,Y,true);
            }
        }
        fill_rect(0,49,127,55,false);
        char b[40],*o=b;
        o=cat(o,L("melodia ","tune "));
        o=put_u32(o,(uint32_t)tune+1u);
        cat(o,L("  PTT salwa 1/2/3","  PTT salvo 1/2/3"));
        tiny_c(b,50);
        A->blit_full();
        uint8_t k=A->get_key();
        if(k==APP_KEY_EXIT||k==APP_KEY_MENU) break;
        bool edge=k!=prev; prev=k;
        if(k==APP_KEY_SAVER||k==APP_KEY_WAKE) A->backlight_update();
        if(edge&&k==APP_KEY_PTT)
            burst((int16_t)(64<<3),(int16_t)(24<<3),
                  (uint8_t)(A->rand32()%3u));
        if(edge&&k>=APP_KEY_1&&k<=APP_KEY_3){
            tune=(uint8_t)(k-APP_KEY_1); note=0; note_left=0;
            S.tune=tune; cfg_save_now();
        }
        if(edge&&k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now(); }
        A->delay_ms(50);
    }
    tone_off();
    A->led(false);
    wait_release();
    S.mode=M_MENU;
}
