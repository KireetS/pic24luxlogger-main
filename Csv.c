/* Csv.c - the log files' CSV format, for Storage
 *
 * Numbers are written and read digit by digit instead of with sprintf and
 * sscanf: on the PIC24 those two take about 15 KB of flash, this file about
 * 1.2 KB.
 */
#include "Csv.h"

// Writes value as exactly `digits` decimal digits, with leading zeros.
static char *PutFixed(char *p, uint32_t value, uint8_t digits) {
    for (uint8_t i = digits; i > 0; i--) {
        p[i - 1] = (char)('0' + value % 10);
        value /= 10;
    }
    return p + digits;
}

// Writes value with no leading zeros.
static char *PutNumber(char *p, uint16_t value) {
    char digits[5];             // 65535 has five
    uint8_t n = 0;
    do {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    while (n > 0)
        *p++ = digits[--n];
    return p;
}

// Reads exactly `digits` decimal digits and moves *p past them. False, and
// nothing moved, if any of them is not a digit.
static bool GetFixed(const char **p, uint8_t digits, uint32_t *value) {
    uint32_t v = 0;
    for (uint8_t i = 0; i < digits; i++) {
        char c = (*p)[i];
        if (c < '0' || c > '9')
            return false;
        v = v * 10 + (uint32_t)(c - '0');
    }
    *p += digits;
    *value = v;
    return true;
}

static char Upper(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

void Csv_FileName(uint32_t day, char name[CSV_NAME_SIZE]) {
    char *p = PutFixed(name, day, 8);
    const char *ext = ".CSV";
    while (*ext)
        *p++ = *ext++;
    *p = '\0';
}

bool Csv_DayFromFileName(const char *name, uint32_t *day) {
    uint32_t d;
    if (!GetFixed(&name, 8, &d))
        return false;
    const char *ext = ".CSV";
    for (uint8_t i = 0; i < 5; i++)     // ".CSV" and the closing NUL, any letter case
        if (Upper(name[i]) != ext[i])
            return false;
    uint16_t year  = (uint16_t)(d / 10000);
    uint8_t  month = (uint8_t)(d / 100 % 100);
    uint8_t  date  = (uint8_t)(d % 100);
    if (year < 2000 || year > 2099 || month < 1 || month > 12 || date < 1 || date > 31)
        return false;
    *day = d;
    return true;
}

uint8_t Csv_FormatRow(const LogEntry *e, char row[CSV_ROW_SIZE]) {
    char *p = row;
    p = PutFixed(p, e->hour, 2);
    *p++ = ':';
    p = PutFixed(p, e->minute, 2);
    *p++ = ':';
    *p++ = '0';                 // readings are taken at :00 seconds
    *p++ = '0';
    *p++ = ',';
    p = PutNumber(p, e->lux);
    *p++ = ',';
    *p++ = e->saturated ? '1' : '0';
    *p++ = '\r';
    *p++ = '\n';
    *p = '\0';
    return (uint8_t)(p - row);
}

bool Csv_ParseRow(const char *row, uint32_t day, LogEntry *e) {
    uint32_t hour, minute, second, lux = 0;
    if (!GetFixed(&row, 2, &hour)   || *row++ != ':' ||
        !GetFixed(&row, 2, &minute) || *row++ != ':' ||
        !GetFixed(&row, 2, &second) || *row++ != ',')
        return false;
    if (hour > 23 || minute > 59 || second > 59)
        return false;
    uint8_t digits = 0;
    while (*row >= '0' && *row <= '9') {
        lux = lux * 10 + (uint32_t)(*row++ - '0');
        if (++digits > 5 || lux > 0xFFFF)
            return false;
    }
    if (digits == 0 || *row++ != ',')
        return false;
    char flag = *row++;         // saturated: 1 or 0
    if (flag != '0' && flag != '1')
        return false;
    if (*row == '\r')
        row++;
    if (*row == '\n')
        row++;
    if (*row != '\0')           // anything else after the flag
        return false;
    e->day    = day;
    e->hour   = (uint8_t)hour;
    e->minute = (uint8_t)minute;
    e->lux    = (uint16_t)lux;
    e->saturated = flag == '1';
    return true;
}
