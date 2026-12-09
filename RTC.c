/* RTC.c - date and time for the PIC24F Starter Kit
 *
 * The RTCC keeps date and time as BCD in four 16-bit registers. They are
 * reached one after another through a single window, RTCVAL, selected by
 * RTCPTR:
 *
 *   RTCPTR = 3: year            (low byte)
 *   RTCPTR = 2: month | day
 *   RTCPTR = 1: weekday | hour
 *   RTCPTR = 0: minute | second
 *
 * Every access to RTCVAL moves RTCPTR down by one, so after setting it to 3,
 * four reads (or four writes) walk through the whole date and time.
 * The alarm registers work the same way through ALRMVAL and ALRMPTR.
 */
#include <xc.h>
#include "RTC.h"

#ifdef __XC16__
#define PERSISTENT __attribute__((persistent))  // not cleared at startup
#else
#define PERSISTENT                              // host tests
#endif

// Written by RTC_Set(). A persistent variable survives resets but not a
// power-up, so it tells a clock set by hand from one that only started at
// the build time.
#define SET_MARKER 0x5E7Cu
static uint16_t setMarker PERSISTENT;

static uint8_t ToBcd(uint8_t value) { return (uint8_t)(((value / 10) << 4) | (value % 10)); }
static uint8_t FromBcd(uint8_t bcd) { return (uint8_t)((bcd >> 4) * 10 + (bcd & 0x0F)); }

static bool IsLeapYear(uint16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static uint8_t DaysInMonth(uint16_t year, uint8_t month) {
    static const uint8_t days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (month == 2 && IsLeapYear(year)) ? 29 : days[month - 1];
}

// Day of the week, 0 = Sunday (Sakamoto's method).
static uint8_t Weekday(uint16_t year, uint8_t month, uint8_t day) {
    static const uint8_t offset[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (month < 3) year--;
    return (uint8_t)((year + year / 4 - year / 100 + year / 400 + offset[month - 1] + day) % 7);
}

static bool IsValid(const DateTime *t) {
    return t->year >= 2000 && t->year <= 2099 &&
           t->month >= 1 && t->month <= 12 &&
           t->day >= 1 && t->day <= DaysInMonth(t->year, t->month) &&
           t->hour < 24 && t->minute < 60 && t->second < 60;
}

// Turns the compiler's __DATE__ ("Dec  9 2026") and __TIME__ ("14:32:05")
// into a DateTime.
static void ParseBuildTime(const char *date, const char *time, DateTime *t) {
    static const char names[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    uint8_t m = 0;
    while (m < 11 && !(names[3 * m] == date[0] && names[3 * m + 1] == date[1] &&
                       names[3 * m + 2] == date[2]))
        m++;
    t->month  = (uint8_t)(m + 1);
    t->day    = (uint8_t)((date[4] == ' ' ? 0 : (date[4] - '0') * 10) + (date[5] - '0'));
    t->year   = (uint16_t)((date[7] - '0') * 1000 + (date[8] - '0') * 100 +
                           (date[9] - '0') * 10 + (date[10] - '0'));
    t->hour   = (uint8_t)((time[0] - '0') * 10 + (time[1] - '0'));
    t->minute = (uint8_t)((time[3] - '0') * 10 + (time[4] - '0'));
    t->second = (uint8_t)((time[6] - '0') * 10 + (time[7] - '0'));
}

static void WriteClock(const DateTime *t) {
    __builtin_write_RTCWEN();       // unlock sequence: RTCWREN = 1, needed for RTCEN and RTCVAL
    RCFGCALbits.RTCEN = 0;          // stop the clock while writing
    RCFGCALbits.RTCPTR = 3;
    RTCVAL = ToBcd((uint8_t)(t->year - 2000));
    RTCVAL = (uint16_t)((uint16_t)ToBcd(t->month) << 8) | ToBcd(t->day);
    RTCVAL = (uint16_t)((uint16_t)Weekday(t->year, t->month, t->day) << 8) | ToBcd(t->hour);
    RTCVAL = (uint16_t)((uint16_t)ToBcd(t->minute) << 8) | ToBcd(t->second);
    RCFGCALbits.RTCEN = 1;
    RCFGCALbits.RTCWREN = 0;        // lock again
}

static void ReadRaw(uint16_t raw[4]) {
    RCFGCALbits.RTCPTR = 3;
    for (uint8_t i = 0; i < 4; i++)
        raw[i] = RTCVAL;
}

// Arms the RTCC alarm to fire every minute at :00 seconds, forever.
static void ArmMinuteAlarm(void) {
    ALCFGRPTbits.ALRMEN = 0;        // alarm settings may only change while it is off
    while (RCFGCALbits.RTCSYNC)     // ...and not during a rollover
        ;
    ALCFGRPTbits.AMASK = 0x3;       // 0011: compare the seconds only = once per minute
    ALCFGRPTbits.CHIME = 1;         // repeat forever
    ALCFGRPTbits.ARPT = 0xFF;
    ALCFGRPTbits.ALRMPTR = 2;       // ALRMVAL window, counting down like RTCVAL:
    ALRMVAL = 0x0101;               //   month 1 | day 1    (ignored by the mask)
    ALRMVAL = 0x0000;               //   weekday | hour     (ignored by the mask)
    ALRMVAL = 0x0000;               //   minute  | second = :00
    IFS3bits.RTCIF = 0;
    ALCFGRPTbits.ALRMEN = 1;
}

void RTC_Init(void) {
    __builtin_write_OSCCONL(OSCCON | 0x02);     // SOSCEN = 1: start the 32.768 kHz crystal
    if (!RCFGCALbits.RTCEN) {                   // first start since power-up
        DateTime t;
        ParseBuildTime(__DATE__, __TIME__, &t);
        if (!IsValid(&t)) {
            DateTime fallback = {2026, 1, 1, 0, 0, 0, 0};
            t = fallback;
        }
        WriteClock(&t);
        setMarker = 0;
    }
    ArmMinuteAlarm();
}

bool RTC_IsSet(void) {
    return RCFGCALbits.RTCEN && setMarker == SET_MARKER;
}

bool RTC_Set(const DateTime *t) {
    if (!IsValid(t))
        return false;
    WriteClock(t);
    setMarker = SET_MARKER;
    return true;
}

void RTC_Now(DateTime *t) {
    uint16_t a[4], b[4];
    bool same;
    do {                            // read twice: a rollover between the four reads
        ReadRaw(a);                 // (e.g. 23:59:59 -> 00:00:00) would otherwise
        ReadRaw(b);                 // mix old and new values
        same = a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
    } while (!same);
    t->year    = (uint16_t)(2000 + FromBcd((uint8_t)a[0]));
    t->month   = FromBcd((uint8_t)(a[1] >> 8));
    t->day     = FromBcd((uint8_t)a[1]);
    t->weekday = (uint8_t)((a[2] >> 8) & 0x07);
    t->hour    = FromBcd((uint8_t)a[2]);
    t->minute  = FromBcd((uint8_t)(a[3] >> 8));
    t->second  = FromBcd((uint8_t)a[3]);
}

bool RTC_MinuteElapsed(void) {
    if (!IFS3bits.RTCIF)
        return false;
    IFS3bits.RTCIF = 0;
    return true;
}

uint32_t RTC_DayStamp(const DateTime *t) {
    return (uint32_t)t->year * 10000UL + (uint32_t)t->month * 100UL + t->day;
}
