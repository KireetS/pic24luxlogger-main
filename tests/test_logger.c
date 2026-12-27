/* tests/test_logger.c - unit tests for Logger.c, run on a laptop:
 *
 *   gcc -Wall -I tests/host -o test_logger tests/test_logger.c && ./test_logger
 *
 * Logger.c is tested together with the real RTC.c and LightSensor.c, on the
 * fake registers in tests/host/xc.h: the test sets the clock, the light and
 * the minute alarm the way the hardware would.
 */
#include <stdio.h>
#include <string.h>
#include "../RTC.c"
#include "../LightSensor.c"
#include "../Logger.c"

static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static void Start(void) {       // clock running, sensor ready, buffer empty
    memset(fakeAdcInput, 0, sizeof fakeAdcInput);
    fakeAdcRipple = 0;
    RTC_Init();
    LightSensor_Init();
    Logger_Init();
    IFS3bits.RTCIF = 0;
}

// The clock shows this time, the sensor sees this light (as an ADC reading),
// and the minute alarm fires.
static void Minute(uint32_t day, uint8_t hour, uint8_t minute, uint16_t raw) {
    DateTime t = {(uint16_t)(day / 10000), (uint8_t)(day / 100 % 100), (uint8_t)(day % 100),
                  hour, minute, 0, 0};
    RTC_Set(&t);
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = raw;
    IFS3bits.RTCIF = 1;
}

static void TestRingWraps(void) {
    Logger_Init();
    first = LOGGER_CAPACITY - 1;                     // oldest reading in the last slot
    CHECK(Slot(0) == LOGGER_CAPACITY - 1);
    CHECK(Slot(1) == 0);                             // the next one wraps to the start
    CHECK(Slot(LOGGER_CAPACITY - 1) == LOGGER_CAPACITY - 2);
    Logger_Init();
}

static void TestNoTickNoReading(void) {
    Start();
    CHECK(!Logger_Update());                 // no minute alarm yet
    CHECK(Logger_Pending() == 0);
}

static void TestReadingOnTheMinute(void) {
    Start();
    Minute(20261218, 8, 0, CAL_RAW);         // 08:00, light that reads CAL_LUX
    CHECK(Logger_Update());
    CHECK(!Logger_Update());                 // one reading per tick
    CHECK(Logger_Pending() == 1);

    LogEntry e[4];
    CHECK(Logger_Oldest(e, 4) == 1);
    CHECK(e[0].day == 20261218UL && e[0].hour == 8 && e[0].minute == 0);
    CHECK(e[0].lux == CAL_LUX && !e[0].saturated);
    CHECK(Logger_Pending() == 1);            // looking doesn't remove
}

static void TestSaturatedReading(void) {
    Start();
    Minute(20261218, 12, 0, LIGHT_SENSOR_SATURATED);   // sensor at its limit
    Logger_Update();
    Minute(20261218, 12, 1, 100);                      // ordinary light
    Logger_Update();
    LogEntry e[2];
    CHECK(Logger_Oldest(e, 2) == 2);
    CHECK(e[0].saturated && !e[1].saturated);
}

static void TestOldestFirst(void) {
    Start();
    for (uint8_t m = 0; m < 5; m++) {
        Minute(20261218, 9, m, 100);
        Logger_Update();
    }
    LogEntry e[3];
    CHECK(Logger_Oldest(e, 3) == 3);         // at most max
    CHECK(e[0].minute == 0 && e[1].minute == 1 && e[2].minute == 2);
    Logger_Saved(2);                         // Storage wrote the first two
    CHECK(Logger_Pending() == 3);
    CHECK(Logger_Oldest(e, 3) == 3);
    CHECK(e[0].minute == 2 && e[2].minute == 4);
    Logger_Saved(10);                        // more than there are: all gone
    CHECK(Logger_Pending() == 0);
    CHECK(Logger_Oldest(e, 3) == 0);
}

static void TestOneDayPerBatch(void) {
    Start();
    Minute(20261218, 23, 58, 100); Logger_Update();
    Minute(20261218, 23, 59, 100); Logger_Update();
    Minute(20261219, 0, 0, 100);   Logger_Update();   // midnight: a new file
    LogEntry e[8];
    CHECK(Logger_Oldest(e, 8) == 2);                  // stops at midnight
    CHECK(e[1].day == 20261218UL && e[1].minute == 59);
    Logger_Saved(2);
    CHECK(Logger_Oldest(e, 8) == 1);
    CHECK(e[0].day == 20261219UL && e[0].hour == 0 && e[0].minute == 0);
}

static void TestFullBufferDropsOldest(void) {
    Start();
    for (uint16_t i = 0; i < LOGGER_CAPACITY + 3; i++) {   // no stick for 2 h 3 min
        Minute(20261218, (uint8_t)(i / 60), (uint8_t)(i % 60), 200);
        Logger_Update();
    }
    CHECK(Logger_Pending() == LOGGER_CAPACITY);
    CHECK(Logger_Lost() == 3);
    LogEntry e[1];
    Logger_Oldest(e, 1);
    CHECK(e[0].hour == 0 && e[0].minute == 3);       // 00:00 to 00:02 were dropped
    Logger_Saved(LOGGER_CAPACITY - 1);
    Logger_Oldest(e, 1);
    CHECK(e[0].hour == 2 && e[0].minute == 2);       // the newest is kept
}

static void TestInitEmpties(void) {
    Start();
    Minute(20261218, 10, 0, 100);
    Logger_Update();
    Logger_Init();
    CHECK(Logger_Pending() == 0 && Logger_Lost() == 0);
}

int main(void) {
    TestRingWraps();
    TestNoTickNoReading();
    TestReadingOnTheMinute();
    TestSaturatedReading();
    TestOldestFirst();
    TestOneDayPerBatch();
    TestFullBufferDropsOldest();
    TestInitEmpties();
    if (failures == 0)
        printf("Logger tests: all passed\n");
    return failures ? 1 : 0;
}
