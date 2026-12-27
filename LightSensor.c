/* LightSensor.c - ambient light in lux for the PIC24F Starter Kit
 *
 * The sensor gives a voltage that rises with the light. The PIC24's 10-bit
 * ADC compares it with AVDD (3.3 V): 0 V reads 0 and 3.3 V reads 1023.
 * Every reading averages several conversions to smooth out ADC noise.
 *
 * The ADC is shared: ReadCTMU() and ReadPotentiometer() in TouchSense.c set
 * it up for themselves on every call. So each conversion here sets up the
 * whole ADC too, the same way ReadPotentiometer() does, and switches it off
 * again afterwards.
 */
#include <xc.h>
#include "LightSensor.h"

#define SAMPLES 16  // conversions per reading; 16 x 1023 still fits in 16 bits

// Lux calibration: one ADC reading (CAL_RAW) taken at a known light level
// (CAL_LUX). A phototransistor sensor's output rises in proportion to the
// light, so lux = raw * CAL_LUX / CAL_RAW.
//
// Placeholder until the sensor part is known: a typical TEMT6000 gives
// 0.5 uA per lux (datasheet: 10 uA at 20 lx), which is 5 mV per lux across a
// 10 kOhm load resistor. 500 lx -> 2.5 V -> 2.5 / 3.3 * 1024 = 776.
// To calibrate: put the sensor next to a lux meter (a phone app will do),
// note the lux and LightSensor_ReadRaw(), and put both numbers here.
#define CAL_LUX 500u
#define CAL_RAW 776u

static bool saturated;      // the last reading was at the sensor's limit

// One conversion of the sensor pin: about 16 us.
static uint16_t ConvertOnce(void) {
    AD1CON1 = 0x00E4;               // ADC off; integer result; sample, then convert by itself
    AD1CON2 = 0;                    // reference AVDD/AVSS; one input, no scanning
    AD1CON3 = 0x1F05;               // sample for 31 Tad; Tad = 6 Tcy = 375 ns
    AD1CHS  = LIGHT_SENSOR_CHANNEL; // positive input: the sensor pin; negative input: AVSS
    AD1CSSL = 0;
    AD1CON1bits.ADON = 1;           // start: sampling begins at once
    while (!AD1CON1bits.DONE)       // 31 Tad sampling + 12 Tad conversion
        ;
    uint16_t raw = ADC1BUF0;
    AD1CON1bits.ADON = 0;           // off: saves power, and the next ADC user starts clean
    return raw;
}

static uint16_t RawToLux(uint16_t raw) {
    uint32_t lux = ((uint32_t)raw * CAL_LUX + CAL_RAW / 2) / CAL_RAW;   // rounded
    return lux > 0xFFFFu ? 0xFFFFu : (uint16_t)lux;
}

void LightSensor_Init(void) {
    TRISB    |= (uint16_t)(1u << LIGHT_SENSOR_CHANNEL);     // input again
    AD1PCFGL &= (uint16_t)~(1u << LIGHT_SENSOR_CHANNEL);    // 0 = analog
}

uint16_t LightSensor_ReadRaw(void) {
    uint16_t sum = 0;
    for (uint8_t i = 0; i < SAMPLES; i++)
        sum += ConvertOnce();
    uint16_t raw = (uint16_t)((sum + SAMPLES / 2) / SAMPLES);   // rounded average
    saturated = raw >= LIGHT_SENSOR_SATURATED;
    return raw;
}

uint16_t LightSensor_ReadLux(void) {
    return RawToLux(LightSensor_ReadRaw());
}

bool LightSensor_Saturated(void) {
    return saturated;
}
