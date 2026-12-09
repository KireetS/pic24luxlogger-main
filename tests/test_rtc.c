/* tests/test_rtc.c - unit tests for RTC.c, run on a laptop:
 *
 *   gcc -Wall -I tests/host -o test_rtc tests/test_rtc.c && ./test_rtc
 *
 * RTC.c is included directly so its internal helpers can be tested too;
 * tests/host/xc.h stands in for the PIC24 registers.
 */
#include <stdio.h>
#include <string.h>
#include "../RTC.c"

static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static DateTime Make(uint16_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t s) {
    DateTime t = {y, mo, d, h, mi, s, 0};
    return t;
}

static void PowerUp(void) {    // what the registers look like after a power-up
    memset(&RCFGCALbits, 0, sizeof RCFGCALbits);
    memset(&ALCFGRPTbits, 0, sizeof ALCFGRPTbits);
    memset(fakeClock, 0, sizeof fakeClock);
    memset(fakeAlarm, 0, sizeof fakeAlarm);
    IFS3bits.RTCIF = 0;
    OSCCON = 0;
    setMarker = 0x1234;        // persistent RAM holds garbage after a power-up
}

static void TestBcd(void) {
    for (uint8_t v = 0; v < 100; v++)
        CHECK(FromBcd(ToBcd(v)) == v);
    CHECK(ToBcd(59) == 0x59);
    CHECK(FromBcd(0x23) == 23);
}

static void TestCalendar(void) {
    CHECK(Weekday(2000, 1, 1) == 6);    // Saturday
    CHECK(Weekday(2024, 2, 29) == 4);   // Thursday
    CHECK(Weekday(2026, 12, 9) == 3);   // Wednesday
    CHECK(Weekday(2027, 1, 1) == 5);    // Friday
    CHECK(Weekday(2028, 2, 29) == 2);   // Tuesday
    CHECK(Weekday(2099, 12, 31) == 4);  // Thursday
    CHECK(Weekday(2026, 3, 1) == 0);    // Sunday

    DateTime t;
    t = Make(2028, 2, 29, 12, 0, 0);  CHECK(IsValid(&t));     // leap year
    t = Make(2027, 2, 29, 12, 0, 0);  CHECK(!IsValid(&t));
    t = Make(2026, 2, 29, 12, 0, 0);  CHECK(!IsValid(&t));    // even, but not a leap year
    t = Make(2000, 2, 29, 12, 0, 0);  CHECK(IsValid(&t));     // divisible by 400: leap year
    t = Make(2026, 4, 31, 12, 0, 0);  CHECK(!IsValid(&t));
    t = Make(2026, 13, 1, 12, 0, 0);  CHECK(!IsValid(&t));
    t = Make(2026, 0, 1, 12, 0, 0);   CHECK(!IsValid(&t));
    t = Make(1999, 12, 31, 12, 0, 0); CHECK(!IsValid(&t));
    t = Make(2100, 1, 1, 12, 0, 0);   CHECK(!IsValid(&t));
    t = Make(2026, 12, 9, 24, 0, 0);  CHECK(!IsValid(&t));
    t = Make(2026, 12, 9, 23, 60, 0); CHECK(!IsValid(&t));
    t = Make(2026, 12, 9, 23, 59, 59); CHECK(IsValid(&t));

    t = Make(2026, 12, 9, 0, 0, 0);
    CHECK(RTC_DayStamp(&t) == 20261209UL);
    t = Make(2027, 1, 31, 0, 0, 0);
    CHECK(RTC_DayStamp(&t) == 20270131UL);
}

static void TestBuildTime(void) {
    DateTime t;
    ParseBuildTime("Dec  9 2026", "14:32:05", &t);
    CHECK(t.year == 2026 && t.month == 12 && t.day == 9);
    CHECK(t.hour == 14 && t.minute == 32 && t.second == 5);
    ParseBuildTime("Jan 31 2027", "00:00:59", &t);
    CHECK(t.year == 2027 && t.month == 1 && t.day == 31);
    CHECK(t.hour == 0 && t.minute == 0 && t.second == 59);
    ParseBuildTime("Feb  1 2028", "23:59:00", &t);
    CHECK(t.month == 2 && t.day == 1 && t.hour == 23 && t.minute == 59);
}

static void TestSetAndRead(void) {
    PowerUp();
    RTC_Init();
    CHECK(OSCCON & 0x02);                   // 32 kHz oscillator switched on
    CHECK(RCFGCALbits.RTCEN == 1);          // clock running, from the build time
    CHECK(RCFGCALbits.RTCWREN == 0);        // and locked again
    CHECK(!RTC_IsSet());

    DateTime set = Make(2026, 12, 9, 14, 32, 5), now;
    CHECK(RTC_Set(&set));
    CHECK(RTC_IsSet());
    CHECK(fakeClock[3] == 0x0026);          // BCD, in the documented register layout
    CHECK(fakeClock[2] == 0x1209);
    CHECK(fakeClock[1] == 0x0314);          // Wednesday | 14 h
    CHECK(fakeClock[0] == 0x3205);

    RTC_Now(&now);
    CHECK(now.year == 2026 && now.month == 12 && now.day == 9);
    CHECK(now.hour == 14 && now.minute == 32 && now.second == 5);
    CHECK(now.weekday == 3);

    DateTime bad = Make(2027, 2, 29, 0, 0, 0);
    CHECK(!RTC_Set(&bad));
    RTC_Now(&now);
    CHECK(now.year == 2026 && now.month == 12);   // unchanged
}

static void TestResets(void) {
    PowerUp();
    RTC_Init();
    DateTime set = Make(2026, 12, 9, 8, 0, 0);
    RTC_Set(&set);

    RTC_Init();                             // reset or re-flash: the clock keeps running
    CHECK(RTC_IsSet());
    DateTime now;
    RTC_Now(&now);
    CHECK(now.hour == 8 && now.day == 9);

    PowerUp();                              // power cut: time is only the build time again
    RTC_Init();
    CHECK(!RTC_IsSet());
}

static void TestMinuteAlarm(void) {
    PowerUp();
    RTC_Init();
    CHECK(ALCFGRPTbits.ALRMEN == 1);
    CHECK(ALCFGRPTbits.AMASK == 0x3);       // once per minute
    CHECK(ALCFGRPTbits.CHIME == 1);         // forever
    CHECK(fakeAlarm[0] == 0x0000);          // at :00 seconds

    CHECK(!RTC_MinuteElapsed());
    IFS3bits.RTCIF = 1;                     // the hardware raises the flag at :00
    CHECK(RTC_MinuteElapsed());
    CHECK(!RTC_MinuteElapsed());            // reported once
}

int main(void) {
    TestBcd();
    TestCalendar();
    TestBuildTime();
    TestSetAndRead();
    TestResets();
    TestMinuteAlarm();
    if (failures == 0)
        printf("RTC tests: all passed\n");
    return failures ? 1 : 0;
}
