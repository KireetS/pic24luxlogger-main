/* Csv.h - the log files' CSV format, for Storage
 *
 * One file per day, LUXLOG/YYYYMMDD.CSV (8.3 names: the MDD file system has
 * no long file names). It starts with the header row "time,lux,saturated",
 * then holds one row per reading, such as "08:00:00,312,0": the last field is
 * 1 when the sensor was at its limit. Lines end in CR LF, so the files open
 * cleanly in Excel and Notepad.
 *
 * Text work only, with no USB or file system, so it runs in laptop tests.
 */
#ifndef CSV_H
#define CSV_H

#include <stdbool.h>
#include <stdint.h>
#include "Logger.h"     // LogEntry

#define CSV_DIR       "LUXLOG"
#define CSV_HEADER    "time,lux,saturated\r\n"
#define CSV_NAME_SIZE 13    // "20261218.CSV" and the closing NUL
#define CSV_ROW_SIZE  19    // "23:59:00,65535,1\r\n" and the closing NUL

// The file name for a day such as 20261218: "20261218.CSV".
void Csv_FileName(uint32_t day, char name[CSV_NAME_SIZE]);

// The day in a file name such as "20261218.CSV", for listing the logged
// days. False for any other file on the stick.
bool Csv_DayFromFileName(const char *name, uint32_t *day);

// One reading as a row, "08:00:00,312,0\r\n". Returns its length.
uint8_t Csv_FormatRow(const LogEntry *e, char row[CSV_ROW_SIZE]);

// Reads a row back into e, with the day taken from the file name. False for
// the header row or anything malformed. The row may end in CR LF, LF or
// nothing.
bool Csv_ParseRow(const char *row, uint32_t day, LogEntry *e);

#endif /* CSV_H */
