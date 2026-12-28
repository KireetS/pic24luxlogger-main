/* Storage.c - saving readings to the USB stick and reading them back
 *
 * The logic only: which file, the header row, batches, and reading back.
 * Every file operation goes through StorageFs.h.
 */
#include "Storage.h"
#include "StorageFs.h"
#include "Csv.h"

// One write: the header row (for a new file) and up to STORAGE_MAX_ROWS rows.
static char writeBuffer[sizeof CSV_HEADER - 1 + STORAGE_MAX_ROWS * (CSV_ROW_SIZE - 1) + 1];

// Storage_ReadDay() passes these to ReadLine(), which StorageFs calls back.
static uint32_t readingDay;
static void (*readingCallback)(const LogEntry *e);

void Storage_Init(void) {
    StorageFs_Init();
}

void Storage_Update(void) {
    static LogEntry batch[STORAGE_MAX_ROWS];
    StorageFs_Service();
    if (Logger_Pending() < STORAGE_BATCH || !StorageFs_Ready())
        return;
    uint8_t n = Logger_Oldest(batch, STORAGE_MAX_ROWS);   // all from one day
    if (Storage_Append(batch, n))
        Logger_Saved(n);                                 // only now forget them
}

bool Storage_IsReady(void) {
    return StorageFs_Ready();
}

bool Storage_Append(const LogEntry *e, uint8_t n) {
    if (n == 0)
        return true;
    if (n > STORAGE_MAX_ROWS || !StorageFs_Ready())
        return false;
    for (uint8_t i = 1; i < n; i++)
        if (e[i].day != e[0].day)                        // one day, one file
            return false;

    char name[CSV_NAME_SIZE];
    Csv_FileName(e[0].day, name);
    uint16_t length = 0;
    if (!StorageFs_Exists(name))                         // a new day's file
        for (const char *h = CSV_HEADER; *h; h++)
            writeBuffer[length++] = *h;
    for (uint8_t i = 0; i < n; i++)
        length += Csv_FormatRow(&e[i], &writeBuffer[length]);
    return StorageFs_Append(name, writeBuffer, length);
}

// Adds day to days[0..n-1], which stays in ascending order. When the list
// is full, the oldest day makes room, unless the new one is older still.
static uint8_t AddDay(uint32_t *days, uint8_t n, uint8_t max, uint32_t day) {
    if (max == 0)
        return 0;
    if (n == max) {
        if (day <= days[0])
            return n;
        for (uint8_t i = 1; i < n; i++)                  // drop the oldest
            days[i - 1] = days[i];
        n--;
    }
    uint8_t i = n;
    while (i > 0 && days[i - 1] > day) {                 // make room in order
        days[i] = days[i - 1];
        i--;
    }
    days[i] = day;
    return (uint8_t)(n + 1);
}

uint8_t Storage_ListDays(uint32_t *days, uint8_t max) {
    char name[CSV_NAME_SIZE];
    uint32_t day;
    uint8_t n = 0;
    if (!StorageFs_Ready())
        return 0;
    for (bool found = StorageFs_FirstFile(name); found; found = StorageFs_NextFile(name))
        if (Csv_DayFromFileName(name, &day))             // skips any other file
            n = AddDay(days, n, max, day);
    return n;
}

static void ReadLine(const char *line) {
    LogEntry e;
    if (Csv_ParseRow(line, readingDay, &e))              // skips the header and bad rows
        readingCallback(&e);
}

bool Storage_ReadDay(uint32_t day, void (*cb)(const LogEntry *e)) {
    char name[CSV_NAME_SIZE];
    if (!StorageFs_Ready())
        return false;
    Csv_FileName(day, name);
    readingDay = day;
    readingCallback = cb;
    return StorageFs_ReadLines(name, ReadLine);
}
