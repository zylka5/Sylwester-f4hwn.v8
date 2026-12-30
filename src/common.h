/* Sylwester (New Year) for F4HWN Fusion v8.0.0, API 5, header v2,
 * paged, author zylka. Port/wypas of the old 4 KiB overlay
 * Sylwester v1.0: countdown 10..0, particle fireworks, LED strobe,
 * fanfare + Auld Lang Syne, radio toasts. New in the paged pool:
 * 128 particles / rockets / 4 burst shapes, 24 toasts PL + 24 EN,
 * 3 tunes (Auld Lang Syne, Sto lat, Ode to Joy), PL/EN on F, and a
 * read-only PY32 RTC countdown to midnight on 31.12 (the RTC is
 * set by the Zegar app; this app never writes it).
 * Leaves: 0 menu, 1 countdown/midnight, 2 fireworks, 3 toasts,
 * 4 set time/date, 5 ZGSYNC sync (same protocol as Zegar).
 * All writable state lives in the root. PTT is only a key; the
 * transmitter is never keyed. */
#ifndef COMMON_H
#define COMMON_H
#include <stdint.h>
#include <stdbool.h>
#include "app_api.h"

enum { M_MENU, M_COUNT, M_FIRE, M_TOAST, M_EDIT, M_SYNC, M_SYNC2, M_QUIT };
#define NTOAST 24
#define NTUNE 3

typedef struct {
    uint8_t mode, lang, arg, tune, toast;
    uint8_t sync_port, sync_pref; /* claimed: 0 none 1 USB 2 K-plug; pref 0 K-plug 1 USB */
    uint8_t edit_sub, edit_n, edit[6]; /* edit_sub 0=time 1=date */
    uint8_t auto_sup; /* user aborted auto last-10s: do not re-trigger */
} state_t;
extern const app_api_t *A;
extern state_t S;
#define L(pl, en) (S.lang ? (en) : (pl))

/* root helpers (also called from leaves) */
uint8_t slen(const char *s);
void tiny_clip(const char *s, int16_t x, int16_t y);
void tiny_c(const char *s, int16_t y);
void bold_c(const char *s, uint8_t line);   /* clipped to 18 chars */
char *cat(char *o, const char *s);
char *put_u32(char *o, uint32_t v);
char *put2(char *o, uint32_t v);
void px(int16_t x, int16_t y, bool black);
void fill_rect(int16_t x1, int16_t y1, int16_t x2, int16_t y2,
               bool black);   /* draw_rect is outline-only in firmware */
void stars(uint8_t n);        /* fixed star field, y 0..47 */
int8_t sn(int16_t i);         /* sine, period 64, +-127 */
int8_t cs(int16_t i);
void set_freq(uint16_t f);
void tone_on(void);
void tone_off(void);
void cfg_save_now(void);
void wait_release(void);
uint8_t key_edge(void);       /* one press, waits for release */
/* Read-only RTC (PY32 LSI, epoch 2025-01-01, as in Zegar v3.5):
 * enables the APB clocks exactly like Zegar, never writes CNT/PRL/
 * BDCR. False when the RTC is not running or the date is implausible
 * (never set in Zegar). */
bool rtc_now(uint32_t *cnt);
void date_from_days(uint32_t days, uint16_t *y, uint8_t *m, uint8_t *d);
uint32_t days_from_date(uint16_t y, uint8_t m, uint8_t d);
#endif
