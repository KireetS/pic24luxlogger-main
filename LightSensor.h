/* LightSensor.h - ambient light in lux for the PIC24F Starter Kit
 *
 * Reads the analog light sensor through the 10-bit ADC and converts the
 * reading to lux. Call it from the main loop only: the touch pads and the
 * potentiometer use the same ADC (see docs/hardware-notes.md).
 */
#ifndef LIGHTSENSOR_H
#define LIGHTSENSOR_H

#include <stdint.h>

// Analog input the sensor's OUT pin is wired to: ANx is pin RBx.
// AN2 is the example in docs/hardware-notes.md; confirm on the board
// schematic before wiring. Set it to 0 to read the potentiometer instead,
// to try everything out before the sensor is wired.
#ifndef LIGHT_SENSOR_CHANNEL
#define LIGHT_SENSOR_CHANNEL 2
#endif

// Makes the sensor pin an analog input again. Call it after CTMUInit(),
// which turns most PORTB pins into outputs.
void LightSensor_Init(void);

// The sensor voltage as an ADC reading, averaged over several conversions:
// 0 = 0 V (dark) .. 1023 = 3.3 V. Near 1023 the sensor is saturated: it is
// brighter than this sensor and load resistor can measure.
uint16_t LightSensor_ReadRaw(void);

// The light level in lux (calibration in LightSensor.c).
uint16_t LightSensor_ReadLux(void);

#endif /* LIGHTSENSOR_H */
