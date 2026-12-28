/* Storage.h - saving readings to the USB stick and reading them back
 *
 * One CSV file per day in the stick's LUXLOG folder (format in Csv.h).
 * Storage takes readings from the Logger in batches and lets the Logger
 * forget them only once they are written, so a missing or full stick loses
 * nothing that still fits in the Logger's RAM buffer.
 *
 * The file work goes through StorageFs.h: on the board that is the USB stick
 * (StorageFs.c, still a placeholder that reports no stick), in laptop tests
 * a fake in memory.
 */
#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stdint.h>
#include "Logger.h"     // LogEntry

#define STORAGE_BATCH    5   // write once this many readings are waiting (5 minutes)
#define STORAGE_MAX_ROWS 10  // most readings Storage_Append() takes at once

// Starts the USB host. Call it once, after Logger_Init().
void Storage_Init(void);

// Call from the main loop. Keeps the USB host running and, once
// STORAGE_BATCH readings are waiting in the Logger and a stick is in,
// writes the oldest of them and lets the Logger forget them.
void Storage_Update(void);

// True while a stick is mounted and can be written.
bool Storage_IsReady(void);

// Appends n readings, all from one day, to that day's file, starting the
// file with its header row if it is new. False, and nothing written, if
// there is no stick, the write fails, n is over STORAGE_MAX_ROWS or the
// readings are from more than one day.
bool Storage_Append(const LogEntry *e, uint8_t n);

// Fills days with the logged days (YYYYMMDD) found on the stick, oldest
// first, and returns how many. If there are more than max, the newest are
// kept.
uint8_t Storage_ListDays(uint32_t *days, uint8_t max);

// Calls cb() with each reading of the day, in file order. Skips the header
// and any damaged row. False if there is no stick or no file for that day.
bool Storage_ReadDay(uint32_t day, void (*cb)(const LogEntry *e));

#endif /* STORAGE_H */
