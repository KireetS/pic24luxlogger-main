/* FSconfig.h - settings of Microchip's MDD File System (FSIO)
 *
 * FSIO.h includes this file by name.
 */
#ifndef FSCONFIG_H
#define FSCONFIG_H

#include "HardwareProfile.h"

#define FS_MAX_FILES_OPEN 2     // StorageFs has one open at a time
#define MEDIA_SECTOR_SIZE 512

#define ALLOW_WRITES            // add rows to the files
#define ALLOW_DIRS              // the LUXLOG folder
#define ALLOW_FILESEARCH        // FindFirst() and FindNext(), for the list of days
#define SUPPORT_FAT32           // FAT32 sticks as well as FAT16
#define USEREALTIMECLOCK        // files get the RTCC's date and time (set by RTC.c)

// Where the sectors come from: the stick, through the USB mass storage driver.
#ifdef USE_USB_INTERFACE
#define MDD_MediaInitialize    USBHostMSDSCSIMediaInitialize
#define MDD_MediaDetect        USBHostMSDSCSIMediaDetect
#define MDD_SectorRead         USBHostMSDSCSISectorRead
#define MDD_SectorWrite        USBHostMSDSCSISectorWrite
#define MDD_InitIO()
#define MDD_ShutdownMedia      USBHostMSDSCSIMediaReset
#define MDD_WriteProtectState  USBHostMSDSCSIWriteProtectState
#endif

#endif /* FSCONFIG_H */
