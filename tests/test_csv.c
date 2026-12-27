/* tests/test_csv.c - unit tests for Csv.c, run on a laptop:
 *
 *   gcc -Wall -I tests/host -o test_csv tests/test_csv.c && ./test_csv
 *
 * Csv.c only works with text, so it needs no fake registers.
 */
#include <stdio.h>
#include <string.h>
#include "../Csv.c"

static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static LogEntry Entry(uint32_t day, uint8_t hour, uint8_t minute, uint16_t lux, bool saturated) {
    LogEntry e = {day, hour, minute, lux, saturated};
    return e;
}

static void TestFileNames(void) {
    char name[CSV_NAME_SIZE];
    Csv_FileName(20261218UL, name);
    CHECK(strcmp(name, "20261218.CSV") == 0);
    Csv_FileName(20270101UL, name);
    CHECK(strcmp(name, "20270101.CSV") == 0);

    uint32_t day = 0;
    CHECK(Csv_DayFromFileName("20261218.CSV", &day) && day == 20261218UL);
    CHECK(Csv_DayFromFileName("20270101.csv", &day) && day == 20270101UL);  // any letter case
    CHECK(!Csv_DayFromFileName("TEST.CSV", &day));        // other files on the stick
    CHECK(!Csv_DayFromFileName("20261218.TXT", &day));
    CHECK(!Csv_DayFromFileName("20261218.CSVX", &day));
    CHECK(!Csv_DayFromFileName("2026121.CSV", &day));     // only 7 digits
    CHECK(!Csv_DayFromFileName("20261318.CSV", &day));    // month 13
    CHECK(!Csv_DayFromFileName("20261200.CSV", &day));    // day 0
    CHECK(!Csv_DayFromFileName("19991231.CSV", &day));    // before 2000

    bool same = true;                                     // there and back for a month
    for (uint32_t d = 20261201UL; d <= 20261231UL; d++) {
        uint32_t back = 0;
        Csv_FileName(d, name);
        if (!Csv_DayFromFileName(name, &back) || back != d)
            same = false;
    }
    CHECK(same);
}

static void TestFormatRow(void) {
    char row[CSV_ROW_SIZE];
    LogEntry e = Entry(20261218UL, 8, 0, 312, false);
    CHECK(Csv_FormatRow(&e, row) == 16);
    CHECK(strcmp(row, "08:00:00,312,0\r\n") == 0);
    e = Entry(20261218UL, 23, 59, 65535, true);           // the longest row
    CHECK(Csv_FormatRow(&e, row) == CSV_ROW_SIZE - 1);
    CHECK(strcmp(row, "23:59:00,65535,1\r\n") == 0);
    e = Entry(20261218UL, 0, 0, 0, false);
    Csv_FormatRow(&e, row);
    CHECK(strcmp(row, "00:00:00,0,0\r\n") == 0);
    CHECK(strcmp(CSV_HEADER, "time,lux,saturated\r\n") == 0);
}

static void TestParseRow(void) {
    LogEntry e;
    CHECK(Csv_ParseRow("08:00:00,312,0\r\n", 20261218UL, &e));
    CHECK(e.day == 20261218UL && e.hour == 8 && e.minute == 0 && e.lux == 312 && !e.saturated);
    CHECK(Csv_ParseRow("23:59:00,659,1\n", 20261218UL, &e) && e.lux == 659 && e.saturated);  // LF only
    CHECK(Csv_ParseRow("12:30:00,7,0", 20261218UL, &e) && e.minute == 30 && e.lux == 7);

    CHECK(!Csv_ParseRow(CSV_HEADER, 20261218UL, &e));     // the header is not a reading
    CHECK(!Csv_ParseRow("", 20261218UL, &e));
    CHECK(!Csv_ParseRow("8:00:00,312,0", 20261218UL, &e));    // the hour needs two digits
    CHECK(!Csv_ParseRow("24:00:00,1,0", 20261218UL, &e));
    CHECK(!Csv_ParseRow("12:60:00,1,0", 20261218UL, &e));
    CHECK(!Csv_ParseRow("12:00:60,1,0", 20261218UL, &e));
    CHECK(!Csv_ParseRow("12:00:00,,0", 20261218UL, &e));      // no lux
    CHECK(!Csv_ParseRow("12:00:00,65536,0", 20261218UL, &e)); // too big for 16 bits
    CHECK(!Csv_ParseRow("12:00:00,12a,0", 20261218UL, &e));
    CHECK(!Csv_ParseRow("12:00:00,312", 20261218UL, &e));     // no saturated field
    CHECK(!Csv_ParseRow("12:00:00,312,2", 20261218UL, &e));   // saturated is 0 or 1
    CHECK(!Csv_ParseRow("12:00:00,312,0,5", 20261218UL, &e)); // an extra field
    CHECK(!Csv_ParseRow("12:00:00;312,0", 20261218UL, &e));   // wrong separator
}

static void TestRoundTrip(void) {     // every minute of a day, written and read back
    char row[CSV_ROW_SIZE];
    bool same = true;
    for (uint16_t m = 0; m < 24 * 60; m++) {
        LogEntry in = Entry(20261218UL, (uint8_t)(m / 60), (uint8_t)(m % 60),
                            (uint16_t)(m * 45u), m % 7 == 0);
        LogEntry out;
        Csv_FormatRow(&in, row);
        if (!Csv_ParseRow(row, in.day, &out) || out.day != in.day || out.hour != in.hour ||
            out.minute != in.minute || out.lux != in.lux || out.saturated != in.saturated)
            same = false;
    }
    CHECK(same);
}

int main(void) {
    TestFileNames();
    TestFormatRow();
    TestParseRow();
    TestRoundTrip();
    if (failures == 0)
        printf("CSV tests: all passed\n");
    return failures ? 1 : 0;
}
