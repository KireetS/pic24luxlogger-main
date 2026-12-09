/* tests/host/xc.h - FAKE <xc.h> for running module tests on a laptop with gcc.
 *
 * Not used by MPLAB X. It replaces the PIC24 registers that RTC.c touches with
 * plain variables, and copies how the RTCC's register windows behave: every
 * access to RTCVAL / ALRMVAL moves RTCPTR / ALRMPTR down by one.
 */
#ifndef FAKE_XC_H
#define FAKE_XC_H

#include <stdint.h>

static uint16_t OSCCON;

static struct {
    unsigned CAL : 8, RTCPTR : 2, RTCOE : 1, HALFSEC : 1, RTCSYNC : 1, RTCWREN : 1, : 1, RTCEN : 1;
} RCFGCALbits;

static struct {
    unsigned ARPT : 8, ALRMPTR : 2, AMASK : 4, CHIME : 1, ALRMEN : 1;
} ALCFGRPTbits;

static struct {
    unsigned RTCIF : 1;
} IFS3bits;

static uint16_t fakeClock[4];   // [3] year, [2] month|day, [1] weekday|hour, [0] minute|second
static uint16_t fakeAlarm[3];   // [2] month|day, [1] weekday|hour, [0] minute|second

static uint16_t *FakeRtcWindow(void) {
    uint16_t *reg = &fakeClock[RCFGCALbits.RTCPTR];
    if (RCFGCALbits.RTCPTR > 0) RCFGCALbits.RTCPTR--;
    return reg;
}

static uint16_t *FakeAlarmWindow(void) {
    uint16_t *reg = &fakeAlarm[ALCFGRPTbits.ALRMPTR > 2 ? 2 : ALCFGRPTbits.ALRMPTR];
    if (ALCFGRPTbits.ALRMPTR > 0) ALCFGRPTbits.ALRMPTR--;
    return reg;
}

#define RTCVAL  (*FakeRtcWindow())
#define ALRMVAL (*FakeAlarmWindow())

// XC16 built-ins that unlock protected registers.
#define __builtin_write_OSCCONL(value) (OSCCON = (uint16_t)((OSCCON & 0xFF00u) | ((value) & 0xFFu)))
#define __builtin_write_RTCWEN()       (RCFGCALbits.RTCWREN = 1)

#endif /* FAKE_XC_H */
