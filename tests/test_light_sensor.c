/* tests/test_light_sensor.c - unit tests for LightSensor.c, run on a laptop:
 *
 *   gcc -Wall -I tests/host -o test_light_sensor tests/test_light_sensor.c && ./test_light_sensor
 *
 * LightSensor.c is included directly so its internal helpers can be tested too;
 * tests/host/xc.h stands in for the PIC24 registers and the ADC.
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../LightSensor.c"

static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                \
            failures++;                                                   \
        }                                                                 \
    } while (0)

#define SENSOR_BIT ((uint16_t)(1u << LIGHT_SENSOR_CHANNEL))

static void PowerUp(void) {     // what the registers look like after a power-up
    TRISB = 0xFFFF;
    AD1PCFGL = 0;
    AD1CON1 = 0;
    AD1CON2 = AD1CON3 = AD1CHS = AD1CSSL = ADC1BUF0 = 0;
    memset(fakeAdcInput, 0, sizeof fakeAdcInput);
    fakeAdcRipple = 0;
    fakeAdcConversions = 0;
}

static void CtmuInit(void) {    // what CTMUInit() in TouchSense.c does to the pins
    TRISB = 0x1F01;
    AD1PCFGL &= (uint16_t)~0x1F01u;
}

static void TestInit(void) {
    PowerUp();
    CtmuInit();
    LightSensor_Init();
    CHECK(TRISB == (0x1F01 | SENSOR_BIT));  // sensor pin is an input again, no other pin changed
    CHECK(!(AD1PCFGL & SENSOR_BIT));        // and analog

    AD1PCFGL = 0xFFFF;                      // even if every pin had been made digital,
    LightSensor_Init();
    CHECK(AD1PCFGL == (uint16_t)~SENSOR_BIT);   // only the sensor pin turns analog
}

static void TestReadsSensorPin(void) {
    PowerUp();
    CtmuInit();
    LightSensor_Init();
    for (int i = 0; i < 16; i++)
        fakeAdcInput[i] = 1000;             // every other pin, e.g. the potentiometer on AN0
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 300;
    CHECK(LightSensor_ReadRaw() == 300);
    CHECK(AD1CHS == LIGHT_SENSOR_CHANNEL);
    CHECK(AD1CON1bits.ADON == 0);           // ADC switched off again
}

static void TestSetsUpWholeAdc(void) {
    PowerUp();
    LightSensor_Init();
    AD1CON1 = 0x0000;                       // as ReadCTMU() leaves it: manual sampling,
    AD1CON3 = 0x0002;                       // short Tad,
    AD1CHS  = 12;                           // last touch pad selected
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 512;
    CHECK(LightSensor_ReadRaw() == 512);
    CHECK(AD1CON1bits.SSRC == 7 && AD1CON1bits.ASAM == 1);  // converts by itself
    CHECK(AD1CON1bits.FORM == 0);           // plain integer result
    CHECK(AD1CON2 == 0);                    // AVDD/AVSS reference, no scanning
    CHECK(AD1CON3 == 0x1F05);
    CHECK(AD1CSSL == 0);
}

static void TestAverages(void) {
    PowerUp();
    LightSensor_Init();
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 500;
    fakeAdcRipple = 7;                      // conversions give 507, 493, 507, 493, ...
    CHECK(LightSensor_ReadRaw() == 500);    // a single conversion would give 507
    CHECK(fakeAdcConversions == SAMPLES);

    fakeAdcRipple = 0;
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 0;
    CHECK(LightSensor_ReadRaw() == 0);      // dark
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 1023;
    CHECK(LightSensor_ReadRaw() == 1023);   // full scale: the sum must not overflow
}

static void TestSaturation(void) {
    PowerUp();
    LightSensor_Init();
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = LIGHT_SENSOR_SATURATED - 1;
    LightSensor_ReadRaw();
    CHECK(!LightSensor_Saturated());        // just below the limit
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = LIGHT_SENSOR_SATURATED;
    uint16_t lux = LightSensor_ReadLux();
    CHECK(LightSensor_Saturated());         // at the limit
    CHECK(lux == RawToLux(LIGHT_SENSOR_SATURATED));   // the lux value is still given
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 1023;
    LightSensor_ReadRaw();
    CHECK(LightSensor_Saturated());         // the ADC's full scale
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = 100;
    LightSensor_ReadRaw();
    CHECK(!LightSensor_Saturated());        // the next reading clears it
}

static void TestLux(void) {
    CHECK(RawToLux(0) == 0);
    CHECK(RawToLux(CAL_RAW) == CAL_LUX);    // the calibration point
    CHECK(RawToLux(CAL_RAW / 2) == CAL_LUX / 2);

    bool rising = true;                     // more light never gives fewer lux
    for (uint16_t raw = 1; raw <= 1023; raw++)
        if (RawToLux(raw) < RawToLux(raw - 1))
            rising = false;
    CHECK(rising);

    PowerUp();
    LightSensor_Init();
    fakeAdcInput[LIGHT_SENSOR_CHANNEL] = CAL_RAW;
    CHECK(LightSensor_ReadLux() == CAL_LUX);
}

int main(void) {
    TestInit();
    TestReadsSensorPin();
    TestSetsUpWholeAdc();
    TestAverages();
    TestSaturation();
    TestLux();
    if (failures == 0)
        printf("LightSensor tests: all passed\n");
    return failures ? 1 : 0;
}
