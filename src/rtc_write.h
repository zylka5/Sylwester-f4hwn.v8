/* RTC write, same registers/sequence as Zegar v3.5 rtc_write(cnt,-1)
 * plus its rtc_init LSI start when the RTC was never started.
 * Prescaler is kept: if the RTC already runs on LSI, only CNT is
 * written and the PRL shadow in ALR ('PR' marker) is untouched, so
 * Zegar calibration survives. If the RTC is off (fresh radio /
 * battery swap), LSI is started and PRL is written from the ALR
 * shadow when valid, else 32767. Included by the edit/sync leaves
 * only, so the resident root stays inside its 0x680 window. */
#ifndef RTC_WRITE_H
#define RTC_WRITE_H
#define REG32W(a) (*(volatile uint32_t *)(a))
#define W_RCC_APBENR1 REG32W(0x4002103Cu)
#define W_RCC_BDCR    REG32W(0x4002105Cu)
#define W_RCC_CSR     REG32W(0x40021060u)
#define W_PWR_CR1     REG32W(0x40007000u)
#define W_RTC_CRL     REG32W(0x40002804u)
#define W_RTC_PRLH    REG32W(0x40002808u)
#define W_RTC_PRLL    REG32W(0x4000280Cu)
#define W_RTC_CNTH    REG32W(0x40002818u)
#define W_RTC_CNTL    REG32W(0x4000281Cu)
#define W_RTC_ALRH    REG32W(0x40002820u)
#define W_RTC_ALRL    REG32W(0x40002824u)

static void rtc_set(uint32_t cnt){
    W_RCC_APBENR1|=(1u<<28)|(1u<<10);     /* PWREN + RTCAPBEN */
    W_PWR_CR1|=(1u<<8);                   /* DBP */
    int32_t prl=-1;
    if(!((W_RCC_BDCR&0x8000u)&&((W_RCC_BDCR>>8)&3u)==2u)){
        W_RCC_CSR|=1u;                    /* LSION */
        uint32_t g=200000u;
        while(!(W_RCC_CSR&2u)&&g--) ;
        prl=32767;
        if((W_RTC_ALRH&0xFFFFu)==0x5052u &&
           W_RTC_ALRL>=30000u&&W_RTC_ALRL<=36000u)
            prl=(int32_t)(W_RTC_ALRL&0xFFFFu);
        W_RCC_BDCR&=~(3u<<8);
        W_RCC_BDCR|=(2u<<8)|0x8000u;      /* RTCSEL=LSI, RTCEN */
    }
    W_RTC_CRL&=~8u;
    uint32_t g=200000u;
    while(!(W_RTC_CRL&8u)&&g--) ;
    g=200000u;
    while(!(W_RTC_CRL&0x20u)&&g--) ;      /* RTOFF */
    W_RTC_CRL|=0x10u;                     /* CNF */
    if(prl>=0){
        W_RTC_ALRH=0x5052u;               /* 'PR' marker + shadow */
        W_RTC_ALRL=(uint32_t)prl;
        W_RTC_PRLH=(uint32_t)prl>>16;
        W_RTC_PRLL=(uint32_t)prl&0xFFFFu;
    }
    W_RTC_CNTH=cnt>>16;
    W_RTC_CNTL=cnt&0xFFFFu;
    A->delay_ms(5);
    W_RTC_CRL&=~0x10u;
    g=200000u;
    while(!(W_RTC_CRL&0x20u)&&g--) ;
}
#endif
