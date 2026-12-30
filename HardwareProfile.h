/* HardwareProfile.h - what Microchip's libraries ask about this board
 *
 * The MLA includes this file by name. There is little to tell it: the clock
 * is set by INIT_CLOCK() in PIC24FStarter.h (32 MHz, and 48 MHz for USB from
 * the same PLL, which the configuration bits there switch on), and the USB
 * module drives the USB-A port's power pin itself.
 */
#ifndef HARDWARE_PROFILE_H
#define HARDWARE_PROFILE_H

#include <p24Fxxxx.h>

// The MDD File System gets its sectors from the USB mass storage driver
// (the list of functions is in FSconfig.h).
#define USE_USB_INTERFACE

#endif /* HARDWARE_PROFILE_H */
