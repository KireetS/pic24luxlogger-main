/* LightSensor.h - ambient light in lux for the PIC24F Starter Kit
 *
 * Reads the analog light sensor through the 10-bit ADC and converts the
 * reading to lux. Call it from the main loop only: the touch pads and the
 * potentiometer use the same ADC (see docs/hardware-notes.md).
 */
#ifndef LIGHTSENSOR_H
#define LIGHTSENSOR_H

#include <stdbool.h>
#include <stdint.h>

// Analog input the sensor's OUT pin is wired to: ANx is pin RBx.
// AN2 is the example in docs/hardware-notes.md; confirm on the board
// schematic before wiring. Set it to 0 to read the potentiometer instead,
// to try everything out before the sensor is wired.
#ifndef LIGHT_SENSOR_CHANNEL
#define LIGHT_SENSOR_CHANNEL 2
#endif

// Readings at or above this are at the sensor's limit ("saturated"): the
// light may be brighter than the lux value says. A phototransistor's output
// stops a little below 3.3 V, so the limit is under the ADC's 1023.
// Placeholder: 950 (3.06 V). On the board, shine a phone torch at the sensor,
// note where the reading stops rising, and set this a little below it.
#ifndef LIGHT_SENSOR_SATURATED
#define LIGHT_SENSOR_SATURATED 950
#endif

// Makes the sensor pin an analog input again. Call it after CTMUInit(),
// which turns most PORTB pins into outputs.
void LightSensor_Init(void);

// The sensor voltage as an ADC reading, averaged over several conversions:
// 0 = 0 V (dark) .. 1023 = 3.3 V.
uint16_t LightSensor_ReadRaw(void);

// The light level in lux (calibration in LightSensor.c).
uint16_t LightSensor_ReadLux(void);

// True if the last reading was at the sensor's limit (LIGHT_SENSOR_SATURATED
// or more): the real light may have been brighter than its lux value.
bool LightSensor_Saturated(void);

#endif /* LIGHTSENSOR_H */
