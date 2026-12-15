/* tests/host/xc.h - FAKE <xc.h> for running module tests on a laptop with gcc.
 *
 * Not used by MPLAB X. It replaces the PIC24 registers that RTC.c and
 * LightSensor.c touch with plain variables, and copies how the hardware
 * behaves where a module depends on it:
 *   - RTCC: every access to RTCVAL / ALRMVAL moves RTCPTR / ALRMPTR down by one.
 *   - ADC: a conversion started with ADON finishes at once, reading the
 *     selected pin's value from fakeAdcInput.
 *
 * The fakes are not static, and the helpers are static inline, so a test that
 * uses only some of them builds without "defined but not used" warnings.
 */
#ifndef FAKE_XC_H
#define FAKE_XC_H

#include <stdint.h>

/* ---- Oscillator and RTCC (RTC.c) ---- */

uint16_t OSCCON;

struct {
    unsigned CAL : 8, RTCPTR : 2, RTCOE : 1, HALFSEC : 1, RTCSYNC : 1, RTCWREN : 1, : 1, RTCEN : 1;
} RCFGCALbits;

struct {
    unsigned ARPT : 8, ALRMPTR : 2, AMASK : 4, CHIME : 1, ALRMEN : 1;
} ALCFGRPTbits;

struct {
    unsigned RTCIF : 1;
} IFS3bits;

uint16_t fakeClock[4];   // [3] year, [2] month|day, [1] weekday|hour, [0] minute|second
uint16_t fakeAlarm[3];   // [2] month|day, [1] weekday|hour, [0] minute|second

static inline uint16_t *FakeRtcWindow(void) {
    uint16_t *reg = &fakeClock[RCFGCALbits.RTCPTR];
    if (RCFGCALbits.RTCPTR > 0) RCFGCALbits.RTCPTR--;
    return reg;
}

static inline uint16_t *FakeAlarmWindow(void) {
    uint16_t *reg = &fakeAlarm[ALCFGRPTbits.ALRMPTR > 2 ? 2 : ALCFGRPTbits.ALRMPTR];
    if (ALCFGRPTbits.ALRMPTR > 0) ALCFGRPTbits.ALRMPTR--;
    return reg;
}

#define RTCVAL  (*FakeRtcWindow())
#define ALRMVAL (*FakeAlarmWindow())

// XC16 built-ins that unlock protected registers.
#define __builtin_write_OSCCONL(value) (OSCCON = (uint16_t)((OSCCON & 0xFF00u) | ((value) & 0xFFu)))
#define __builtin_write_RTCWEN()       (RCFGCALbits.RTCWREN = 1)

/* ---- Port B and ADC (LightSensor.c) ---- */

uint16_t TRISB = 0xFFFF;    // power-up value: every pin an input
uint16_t AD1PCFGL;          // power-up value 0: every pin analog
uint16_t AD1CON2, AD1CON3, AD1CHS, AD1CSSL, ADC1BUF0;

uint16_t fakeAdcInput[16];  // what each pin ANx measures, 0 .. 1023
uint16_t fakeAdcRipple;     // added to every other conversion and taken off the rest
unsigned fakeAdcConversions;

// AD1CON1 is written both as a whole and bit by bit (AD1CON1bits), so both
// names share one union. Bit-fields fill from bit 0, as on the PIC24.
typedef union {
    uint16_t word;
    struct {
        unsigned DONE : 1, SAMP : 1, ASAM : 1, : 2, SSRC : 3, FORM : 2, : 3, ADSIDL : 1, : 1, ADON : 1;
    } bits;
} FakeAd1con1;

FakeAd1con1 fakeAd1con1;

// Any access to AD1CON1 while a conversion is running finishes it.
static inline FakeAd1con1 *FakeAdc(void) {
    if (fakeAd1con1.bits.ADON && !fakeAd1con1.bits.DONE) {
        int32_t v = fakeAdcInput[AD1CHS & 0x0F];
        v += (fakeAdcConversions % 2 == 0) ? fakeAdcRipple : -(int32_t)fakeAdcRipple;
        ADC1BUF0 = (uint16_t)(v < 0 ? 0 : v > 1023 ? 1023 : v);
        fakeAdcConversions++;
        fakeAd1con1.bits.DONE = 1;
    }
    return &fakeAd1con1;
}

#define AD1CON1     (FakeAdc()->word)
#define AD1CON1bits (FakeAdc()->bits)

#endif /* FAKE_XC_H */
