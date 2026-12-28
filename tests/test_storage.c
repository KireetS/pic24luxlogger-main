/* tests/test_storage.c - unit tests for Storage.c, run on a laptop:
 *
 *   gcc -Wall -I tests/host -o test_storage tests/test_storage.c && ./test_storage
 *
 * Storage.c runs with the real Logger, LightSensor, RTC and Csv code, on the
 * fake registers in tests/host/xc.h and the fake stick in tests/host/fake_fs.c.
 */
#include <stdio.h>
#include <string.h>
#include "../RTC.c"
#include "../LightSensor.c"
#include "../Logger.c"
#include "../Csv.c"
#include "../Storage.c"
#include "host/fake_fs.c"

static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static void Start(void) {       // clock running, empty Logger, an empty stick
    memset(fakeAdcInput, 0, sizeof fakeAdcInput);
    fakeAdcRipple = 0;
    RTC_Init();
    LightSensor_Init();
    Logger_Init();
    Storage_Init();
    FakeFs_Reset();
    IFS3bits.RTCIF = 0;
}

// One minute of the main loop: the clock shows this time, the sensor sees
// this light (as an ADC reading), the Logger takes its reading and Storage
// gets its turn.
static void Minute(uint32_t day, uint8_t hour, uint8_t minute, uint16_t raw) {
    DateTime t = {(uint16_t)(day / 10000), (uint8_t)(day / 100 % 100), (uint8_t)(day % 100),
                  hour, minute, 0, 0};
    RTC_Set(&t);
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = raw;
    IFS3bits.RTCIF = 1;
    Logger_Update();
    Storage_Update();
}

static int CountOf(const char *text, const char *part) {
    int n = 0;
    for (const char *p = text; (p = strstr(p, part)) != NULL; p++)
        n++;
    return n;
}

static void TestWritesEveryFiveReadings(void) {
    Start();
    for (uint8_t m = 0; m < 4; m++)
        Minute(20261218, 8, m, CAL_RAW);                   // light that reads 500 lx
    CHECK(FakeFs_Text("20261218.CSV") == NULL);            // not yet: only four
    CHECK(Logger_Pending() == 4);

    Minute(20261218, 8, 4, CAL_RAW);                       // the fifth
    CHECK(Logger_Pending() == 0);                          // saved, so forgotten
    const char *text = FakeFs_Text("20261218.CSV");
    CHECK(text != NULL && strcmp(text,
        "time,lux,saturated\r\n"
        "08:00:00,500,0\r\n08:01:00,500,0\r\n08:02:00,500,0\r\n"
        "08:03:00,500,0\r\n08:04:00,500,0\r\n") == 0);

    for (uint8_t m = 5; m < 10; m++)                       // the next five
        Minute(20261218, 8, m, LIGHT_SENSOR_SATURATED);
    text = FakeFs_Text("20261218.CSV");
    CHECK(text && CountOf(text, "time,lux") == 1);         // header only once
    CHECK(text && CountOf(text, "\r\n") == 11);            // header and ten rows
    CHECK(text && strstr(text, "08:09:00,612,1\r\n") != NULL);  // saturated marked
}

static void TestNoStickKeepsReadings(void) {
    Start();
    fakeStickIn = false;
    for (uint8_t m = 0; m < 7; m++)
        Minute(20261218, 9, m, 100);
    CHECK(!Storage_IsReady());
    CHECK(Logger_Pending() == 7);                          // all kept in RAM
    CHECK(fakeFileCount == 0);

    fakeStickIn = true;                                    // plugged in again
    Minute(20261218, 9, 7, 100);
    CHECK(Storage_IsReady());
    CHECK(Logger_Pending() == 0);
    const char *text = FakeFs_Text("20261218.CSV");
    CHECK(text && CountOf(text, "\r\n") == 9);             // header and eight rows
}

static void TestFailedWriteIsRetriedOnce(void) {
    Start();
    fakeWritesFail = true;
    for (uint8_t m = 0; m < 5; m++)
        Minute(20261218, 10, m, 100);
    CHECK(Logger_Pending() == 5);                          // kept for the next try

    fakeWritesFail = false;
    Minute(20261218, 10, 5, 100);
    CHECK(Logger_Pending() == 0);
    const char *text = FakeFs_Text("20261218.CSV");
    CHECK(text && CountOf(text, "10:00:00,") == 1);        // written once, no copies
    CHECK(text && CountOf(text, "\r\n") == 7);             // header and six rows
}

static void TestMidnightStartsANewFile(void) {
    Start();
    Minute(20261218, 23, 57, 100);
    Minute(20261218, 23, 58, 100);
    Minute(20261218, 23, 59, 100);
    Minute(20261219, 0, 0, 100);
    Minute(20261219, 0, 1, 100);                           // five waiting, over two days
    const char *old = FakeFs_Text("20261218.CSV");
    CHECK(old && CountOf(old, "\r\n") == 4);               // header and 23:57 to 23:59
    CHECK(FakeFs_Text("20261219.CSV") == NULL);            // the new day waits for five
    CHECK(Logger_Pending() == 2);

    Minute(20261219, 0, 2, 100);
    Minute(20261219, 0, 3, 100);
    Minute(20261219, 0, 4, 100);
    const char *now = FakeFs_Text("20261219.CSV");
    CHECK(now && strncmp(now, "time,lux,saturated\r\n00:00:00,", 29) == 0);
    CHECK(now && CountOf(now, "\r\n") == 6);               // header and 00:00 to 00:04
}

static void TestAppendRules(void) {
    Start();
    LogEntry two[2] = {{20261218UL, 8, 0, 1, false}, {20261219UL, 8, 1, 2, false}};
    CHECK(!Storage_Append(two, 2));                        // two days: refused
    CHECK(fakeFileCount == 0);                             // and nothing written
    LogEntry many[STORAGE_MAX_ROWS + 1];
    for (uint8_t i = 0; i <= STORAGE_MAX_ROWS; i++)
        many[i] = (LogEntry){20261218UL, 8, i, 1, false};
    CHECK(!Storage_Append(many, STORAGE_MAX_ROWS + 1));    // too many at once
    CHECK(Storage_Append(many, STORAGE_MAX_ROWS));         // the most it takes
    CHECK(Storage_Append(many, 0));                        // nothing to do
}

static void TestListDays(void) {
    Start();
    FakeFs_Put("20261218.CSV", CSV_HEADER);
    FakeFs_Put("20261216.CSV", CSV_HEADER);
    FakeFs_Put("NOTES.TXT", "not a log");
    FakeFs_Put("20261217.CSV", CSV_HEADER);
    uint32_t days[4];
    CHECK(Storage_ListDays(days, 4) == 3);                 // NOTES.TXT skipped
    CHECK(days[0] == 20261216UL && days[1] == 20261217UL && days[2] == 20261218UL);
    CHECK(Storage_ListDays(days, 2) == 2);                 // room for two: the newest
    CHECK(days[0] == 20261217UL && days[1] == 20261218UL);
    fakeStickIn = false;
    CHECK(Storage_ListDays(days, 4) == 0);
}

static LogEntry collected[8];
static uint8_t collectedCount;

static void Collect(const LogEntry *e) {
    if (collectedCount < 8)
        collected[collectedCount++] = *e;
}

static void TestReadDay(void) {
    Start();
    FakeFs_Put("20261218.CSV",
        "time,lux,saturated\r\n"
        "08:00:00,312,0\r\n"
        "damaged row\r\n"
        "08:01:00,612,1\r\n"
        "08:02:00,40,0");                                  // last line, no ending
    collectedCount = 0;
    CHECK(Storage_ReadDay(20261218UL, Collect));
    CHECK(collectedCount == 3);                            // header and damage skipped
    CHECK(collected[0].day == 20261218UL && collected[0].hour == 8 && collected[0].lux == 312);
    CHECK(collected[1].minute == 1 && collected[1].saturated);
    CHECK(collected[2].lux == 40 && !collected[2].saturated);

    CHECK(!Storage_ReadDay(20261217UL, Collect));          // no file for that day
    fakeStickIn = false;
    CHECK(!Storage_ReadDay(20261218UL, Collect));          // no stick
}

int main(void) {
    TestWritesEveryFiveReadings();
    TestNoStickKeepsReadings();
    TestFailedWriteIsRetriedOnce();
    TestMidnightStartsANewFile();
    TestAppendRules();
    TestListDays();
    TestReadDay();
    if (failures == 0)
        printf("Storage tests: all passed\n");
    return failures ? 1 : 0;
}
