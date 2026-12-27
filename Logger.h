/* Logger.h - one light reading a minute, kept in RAM until Storage saves it
 *
 * At every minute tick from the RTC, the Logger reads the clock and the light
 * sensor and stores the result as a LogEntry. Storage takes the oldest
 * readings, writes them to the stick, and then tells the Logger they are
 * saved. Until then they wait in RAM, so a missing stick loses nothing until
 * the buffer is full.
 */
#ifndef LOGGER_H
#define LOGGER_H

#include <stdbool.h>
#include <stdint.h>

// One reading. Storage writes it as the CSV row "hh:mm:00,lux,saturated"
// in the file LUXLOG/<day>.CSV.
typedef struct {
    uint32_t day;        // date as YYYYMMDD, e.g. 20261218 (RTC_DayStamp())
    uint8_t  hour;       // 0 .. 23
    uint8_t  minute;     // 0 .. 59; readings are taken at :00 seconds
    uint16_t lux;
    bool     saturated;  // the sensor was at its limit: the light may have been brighter
} LogEntry;

// Readings kept in RAM: 120 is two hours without a stick, in 1200 bytes
// (10 bytes each on the PIC24).
#ifndef LOGGER_CAPACITY
#define LOGGER_CAPACITY 120
#endif

// Empties the buffer.
void Logger_Init(void);

// Call from the main loop. At every minute tick it reads the clock and the
// light sensor, stores one reading and returns true. It uses up the RTC's
// minute tick, so nothing else should call RTC_MinuteElapsed().
bool Logger_Update(void);

// Readings waiting to be saved.
uint8_t Logger_Pending(void);

// Copies up to max of the oldest waiting readings into out, without removing
// them, and returns how many. They are all from one day, so one batch goes
// into one file.
uint8_t Logger_Oldest(LogEntry *out, uint8_t max);

// Forgets the n oldest readings, once Storage has saved them.
void Logger_Saved(uint8_t n);

// Readings dropped because the buffer was full (the oldest go first).
uint16_t Logger_Lost(void);

#endif /* LOGGER_H */
