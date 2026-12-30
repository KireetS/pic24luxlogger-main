/* FAKE of the parts of Microchip's USB stack that StorageFs.c uses, for the
 * laptop test (tests/test_storage_fs.c). The real header is in Microchip/.
 */
#ifndef FAKE_USB_H
#define FAKE_USB_H

#include <stddef.h>
#include <stdint.h>

typedef uint8_t  BYTE;
typedef uint32_t DWORD;
typedef enum { FALSE = 0, TRUE } BOOL;

typedef enum {
    EVENT_VBUS_REQUEST_POWER, EVENT_VBUS_RELEASE_POWER, EVENT_HUB_ATTACH,
    EVENT_UNSUPPORTED_DEVICE, EVENT_CANNOT_ENUMERATE, EVENT_CLIENT_INIT_ERROR,
    EVENT_OUT_OF_MEMORY, EVENT_UNSPECIFIED_ERROR
} USB_EVENT;

void FakeUsbTasks(void);
#define USBTasks()        FakeUsbTasks()
#define USBInitialize(x)  ((void)(x))

#endif /* FAKE_USB_H */
