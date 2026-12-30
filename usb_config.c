/* usb_config.c - the tables Microchip's USB host looks up
 *
 * They say which driver serves which kind of device. Only memory sticks here:
 * mass storage class (0x08), SCSI commands (0x06), bulk-only transport (0x50).
 */
#include "GenericTypeDefs.h"
#include "HardwareProfile.h"
#include "USB/usb.h"
#include "USB/usb_host_msd.h"
#include "USB/usb_host_msd_scsi.h"

// The mass storage driver passes the stick on to the SCSI layer.
CLIENT_DRIVER_TABLE usbMediaInterfaceTable = {
    USBHostMSDSCSIInitialize,
    USBHostMSDSCSIEventHandler,
    0
};

// The drivers the USB host can start, numbered from 0.
CLIENT_DRIVER_TABLE usbClientDrvTable[] = {
    { USBHostMSDInitialize, USBHostMSDEventHandler, 0 }
};

// The devices this host accepts, and the driver (number 0) for each.
USB_TPL usbTPL[] = {
    { INIT_CL_SC_P(0x08ul, 0x06ul, 0x50ul), 0, 0, {TPL_CLASS_DRV} }
};
