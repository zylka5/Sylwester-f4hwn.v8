#include "common.h"

/* Leaf 5: ZGSYNC sync port choice (leaf 6 listens). Firmware
 * allows ONE serial claim per app run, so nothing is claimed
 * until the user picks: 1 USB-C, 2 BT/CH340 K-plug 38400,
 * MENU = saved choice, left/right flips it. Once claimed, the
 * other port needs an app restart. EXIT back, F PL/EN. */

static void claim(uint8_t which){
    S.sync_port=which;
    S.sync_pref=(uint8_t)(which==1u);
    cfg_save_now();
    A->serial_ctl(which==1u?APP_SERIAL_USB:APP_SERIAL_KPLUG,
                  which==2u?38400u:0u);
    A->serial_write(which==1u?APP_SERIAL_USB:APP_SERIAL_KPLUG,
                    "ZGSYNC READY\n",13);
    S.mode=M_SYNC2;
}
static void render(void){
    A->display_clear();
    A->status_clear(); A->draw_battery();
    tiny_clip(L("SYNCHRONIZACJA","TIME SYNC"),2,1);
    tiny_clip("zylka",104,1);
    A->blit_status();
    tiny_clip(L("Wybierz polaczenie:","Choose connection:"),2,12);
    tiny_clip(S.sync_pref?"> 1 USB-C komputer":"  1 USB-C komputer",2,22);
    tiny_clip(S.sync_pref?"  2 BT / kabel CH340":"> 2 BT / kabel CH340",2,30);
    tiny_clip(L("MENU = zaznaczony (>)","MENU = marked (>)"),2,40);
    tiny_clip(L("EXIT wstecz  F jezyk","EXIT back  F language"),2,48);
    A->blit_full();
}

__attribute__((section(".text.entry"),used))
void leaf_main(void){
    wait_release();
    if(S.sync_port){ S.mode=M_SYNC2; return; }  /* already claimed */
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
        if(k==APP_KEY_1){ claim(1u); return; }
        if(k==APP_KEY_2){ claim(2u); return; }
        if(k==APP_KEY_MENU){ claim(S.sync_pref?1u:2u); return; }
        if(A->nav_dir(k)){
            S.sync_pref=!S.sync_pref; cfg_save_now(); render();
        }
    }
}
