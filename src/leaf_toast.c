#include "common.h"

/* Toasts leaf: 24 radio toasts PL + 24 EN (bold, <=18 chars each,
 * audited). PTT = random + jingle, left/right = browse, F = PL/EN,
 * EXIT/MENU = menu. */
static const char *const TOAST_PL[NTOAST]={
    "59+20 w Nowym Roku","SWR zawsze 1.0","Propagacja caly rok",
    "Baterii nigdy brak","Czystych kanalow","DX z kazdej strony",
    "Antena stoi prosto","Pile-up tylko twoj","QRM omija cie z dala",
    "73 i do uslyszenia","RST zawsze 599","Zero zaklocen w domu",
    "Sasiad lubi anteny","Kabel bez strat","Zasilacz bez brumu",
    "PTT nigdy nie klei","VFO stoi jak drut","Squelch tylko szepcze",
    "Pasmo otwarte noca","Log pelen DX-ow","QSL karta od reki",
    "Final tylko z toba","Echo tylko w gorach","Do zobaczenia w eterze",
};
static const char *const TOAST_EN[NTOAST]={
    "59+20 all year long","SWR always 1.0","Propagation all year",
    "Battery never flat","Clear channels","DX from everywhere",
    "Antenna stands tall","Pile-up all yours","QRM stays far away",
    "73 and hear you soon","RST always 599","No noise at home",
    "Neighbours love RF","Lossless feedline","Hum-free power supply",
    "PTT never sticks","VFO rock steady","Squelch just whispers",
    "Band open all night","Log full of DX","QSL card by return",
    "Finals only with you","Echo only in hills","See you on the air",
};
static const char *toast_text(uint8_t i){
    return S.lang?TOAST_EN[i]:TOAST_PL[i];
}
static void jingle(void){
    tone_on();
    set_freq(1046); A->delay_ms(150);
    set_freq(1318); A->delay_ms(150);
    set_freq(1568); A->delay_ms(280);
    tone_off();
}
static void draw(void){
    A->display_clear();
    stars(26);
    /* champagne glass, right side */
    for(int16_t i=0;i<10;i++){
        px((int16_t)(108+i/2),(int16_t)(12+i),true);
        px((int16_t)(122-i/2),(int16_t)(12+i),true);
    }
    fill_rect(113,22,117,22,true);
    fill_rect(115,23,115,34,true);
    fill_rect(108,35,122,35,true);
    px(112,16,true); px(116,13,true); px(119,18,true);  /* bubbles */
    bold_c(L("SZCZESLIWEGO","HAPPY"),0);
    bold_c(L("NOWEGO ROKU!","NEW YEAR!"),1);
    /* toast text, wrapped to two bold lines if needed */
    const char *s=toast_text(S.toast);
    uint8_t n=slen(s);
    if(n<=18u){
        bold_c(s,3);
    }else{
        char b[19];
        uint8_t cut=18;
        while(cut>0u&&s[cut]!=' ') cut--;
        if(cut==0u) cut=18;
        for(uint8_t i=0;i<cut;i++) b[i]=s[i];
        b[cut]=0;
        bold_c(b,3);
        bold_c(s+cut+(s[cut]==' '?1:0),4);
    }
    char b[32],*o=b;
    o=cat(o,"toast ");
    o=put_u32(o,(uint32_t)S.toast+1u);
    *o++='/'; o=put_u32(o,NTOAST);
    cat(o,L("  PTT losowy <>","  PTT random <>"));
    tiny_c(b,50);
    A->blit_full();
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    if(S.toast>=NTOAST) S.toast=0;
    draw();
    if(S.arg) jingle();
    for(;;){
        uint8_t k=key_edge();
        if(k==APP_KEY_EXIT||k==APP_KEY_MENU){ S.mode=M_MENU; return; }
        if(k==APP_KEY_F){ S.lang=!S.lang; cfg_save_now(); draw(); }
        else if(k==APP_KEY_PTT){
            S.toast=(uint8_t)(A->rand32()%NTOAST);
            draw(); jingle();
        }
        else if(k==APP_KEY_DOWN){
            S.toast=(uint8_t)((S.toast+1u)%NTOAST); draw(); }
        else if(k==APP_KEY_UP){
            S.toast=(uint8_t)((S.toast+NTOAST-1u)%NTOAST); draw(); }
    }
}
