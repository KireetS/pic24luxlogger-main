/* Logger.c - one light reading a minute, kept in RAM until Storage saves it
 *
 * The readings sit in a ring buffer: a fixed array used as a circle. `first`
 * is where the oldest reading is and `count` is how many there are. A new
 * reading goes in after the newest one, wrapping round to the start of the
 * array. When the buffer is full, the oldest reading is dropped to make room,
 * so after a long time without a stick the newest readings survive.
 */
#include "Logger.h"
#include "RTC.h"
#include "LightSensor.h"

#if LOGGER_CAPACITY < 1 || LOGGER_CAPACITY > 255
#error "LOGGER_CAPACITY must be 1 to 255: the counts are 8-bit"
#endif

static LogEntry buffer[LOGGER_CAPACITY];
static uint8_t  first;   // where the oldest reading is
static uint8_t  count;   // readings in the buffer
static uint16_t lost;    // readings dropped because the buffer was full

// Where the i-th oldest reading is (i = 0 is the oldest).
static uint8_t Slot(uint8_t i) {
    uint16_t slot = (uint16_t)first + i;
    return (uint8_t)(slot >= LOGGER_CAPACITY ? slot - LOGGER_CAPACITY : slot);
}

static void Store(const LogEntry *e) {
    if (count == LOGGER_CAPACITY) {     // full: drop the oldest to make room
        first = Slot(1);
        count--;
        if (lost < 0xFFFF)
            lost++;
    }
    buffer[Slot(count)] = *e;
    count++;
}

void Logger_Init(void) {
    first = 0;
    count = 0;
    lost = 0;
}

bool Logger_Update(void) {
    if (!RTC_MinuteElapsed())
        return false;
    DateTime now;
    RTC_Now(&now);
    LogEntry e;
    e.day    = RTC_DayStamp(&now);
    e.hour   = now.hour;
    e.minute = now.minute;
    e.lux    = LightSensor_ReadLux();
    e.saturated = LightSensor_Saturated();
    Store(&e);
    return true;
}

uint8_t Logger_Pending(void) {
    return count;
}

uint8_t Logger_Oldest(LogEntry *out, uint8_t max) {
    uint8_t n = 0;
    while (n < max && n < count) {
        const LogEntry *e = &buffer[Slot(n)];
        if (n > 0 && e->day != out[0].day)   // stop at midnight: one file per batch
            break;
        out[n++] = *e;
    }
    return n;
}

void Logger_Saved(uint8_t n) {
    if (n > count)
        n = count;
    first = Slot(n);
    count = (uint8_t)(count - n);
}

uint16_t Logger_Lost(void) {
    return lost;
}
