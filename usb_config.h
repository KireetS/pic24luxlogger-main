/* usb_config.h - settings of Microchip's USB stack: a host for one stick
 *
 * usb.h includes this file by name. The values are the ones Microchip's own
 * demos use on this board.
 */
#ifndef USB_CONFIG_H
#define USB_CONFIG_H

#define USB_SUPPORT_HOST                        // the board is the USB host
#define USB_PING_PONG_MODE           USB_PING_PONG__FULL_PING_PONG

#define NUM_TPL_ENTRIES              1          // one kind of device (usb_config.c)
#define USB_MAX_MASS_STORAGE_DEVICES 1

#define USB_SUPPORT_BULK_TRANSFERS              // how a stick moves its data
#define USB_NUM_CONTROL_NAKS         200        // "busy" answers before giving up
#define USB_NUM_BULK_NAKS            20000      // generous, for slow sticks
#define USB_INITIAL_VBUS_CURRENT     (100 / 2)  // 100 mA, given in steps of 2
#define USB_INSERT_TIME              (250 + 1)  // ms a new stick gets to power up

// Called by the stack to report events; it is in StorageFs.c.
#define USB_HOST_APP_EVENT_HANDLER   USB_ApplicationEventHandler

// The stack's work for one pass of the main loop, and its start-up. The mass
// storage driver calls USBTasks() itself while it waits for the stick.
#define USBTasks()       do { USBHostTasks(); USBHostMSDTasks(); } while (0)
#define USBInitialize(x) do { USBHostInit(x); } while (0)

#endif /* USB_CONFIG_H */
