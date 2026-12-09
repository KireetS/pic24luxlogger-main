/* RTC.h - date and time for the PIC24F Starter Kit
 *
 * Uses the PIC24's RTCC module, clocked by the 32.768 kHz crystal on the
 * secondary oscillator. Gives the rest of the firmware the current date and
 * time, a tick once per minute for the logger, and YYYYMMDD day numbers for
 * Storage.
 */
#ifndef RTC_H
#define RTC_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t year;     // 2000 .. 2099 (the RTCC stores two digits)
    uint8_t  month;    // 1 .. 12
    uint8_t  day;      // 1 .. 31
    uint8_t  hour;     // 0 .. 23
    uint8_t  minute;   // 0 .. 59
    uint8_t  second;   // 0 .. 59
    uint8_t  weekday;  // 0 = Sunday .. 6 = Saturday; set by RTC_Now(), ignored by RTC_Set()
} DateTime;

// Starts the 32.768 kHz oscillator, the clock and the minute alarm.
// After a power-up the clock starts at the time this file was compiled;
// after any other reset (including re-flashing) it keeps running.
void RTC_Init(void);

// True once the time was set with RTC_Set(). False after a power-up, when
// the clock only runs from the build time, so the UI can ask for the time.
bool RTC_IsSet(void);

// Sets date and time. Returns false, and changes nothing, if a field is out of range.
bool RTC_Set(const DateTime *t);

// Reads the current date and time.
void RTC_Now(DateTime *t);

// True once per minute, when the seconds reach :00. Call it from the main
// loop; it clears the alarm flag itself.
bool RTC_MinuteElapsed(void);

// The date as a number, e.g. 20261209: the day format Storage uses.
uint32_t RTC_DayStamp(const DateTime *t);

#endif /* RTC_H */
