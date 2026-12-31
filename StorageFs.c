/* StorageFs.c - the file operations Storage needs, on the USB stick
 *
 * Built on Microchip's legacy MLA v2013-06-15, copied into Microchip/ (see
 * Getting Started in the README; it is not committed). Three of its layers
 * do the work, from the bottom up:
 *
 *   USB host          usb_host.c           powers the USB-A port and notices
 *                                          a stick coming in or going out
 *   mass storage      usb_host_msd.c,      reads and writes the stick in
 *                     usb_host_msd_scsi.c  512-byte sectors
 *   MDD File System   FSIO.c               turns those sectors into FAT
 *                                          folders and files
 *
 * Our settings for them are in usb_config.c/.h, FSconfig.h and
 * HardwareProfile.h. Every file Storage asks for is in the LUXLOG folder.
 */
#include "StorageFs.h"
#include "USB/usb.h"
#include "USB/usb_host_msd.h"         // USBTasks() calls USBHostMSDTasks()
#include "USB/usb_host_msd_scsi.h"
#include "MDD File System/FSIO.h"

static char folder[] = "LUXLOG";    // FSchdir() and FSmkdir() take a char *

// Passes of the main loop (a few seconds) before mounting is tried again.
#define RETRY_PASSES 200

static bool mounted;                // FSInit() has read the stick that is in now
static uint8_t retryIn;             // passes left until the next try to mount
static SearchRec found;             // FindFirst() and FindNext() keep their place here

void StorageFs_Init(void) {
    mounted = false;
    retryIn = 0;
    USBInitialize(0);
}

// Reads the stick's file system and makes LUXLOG the folder to work in,
// creating it on a new stick.
static bool Mount(void) {
    if (!FSInit())
        return false;
    if (FSchdir(folder) == 0)
        return true;
    return FSmkdir(folder) == 0 && FSchdir(folder) == 0;
}

void StorageFs_Service(void) {
    USBTasks();                             // the USB host's work, on every pass
    if (!USBHostMSDSCSIMediaDetect()) {     // no stick, or it was pulled out
        mounted = false;
        retryIn = 0;                        // the next one is tried at once
    } else if (retryIn > 0) {
        retryIn--;
    } else if (!mounted) {                  // a stick that has just come in
        mounted = Mount();
        if (!mounted)                       // e.g. not FAT: don't stall the loop
            retryIn = RETRY_PASSES;
    }
}

bool StorageFs_Ready(void) {
    return mounted;
}

bool StorageFs_Exists(const char *name) {
    if (!mounted)
        return false;
    FSFILE *file = FSfopen(name, FS_READ);
    if (file == NULL)
        return false;
    FSfclose(file);
    return true;
}

bool StorageFs_Append(const char *name, const char *text, uint16_t length) {
    if (!mounted)
        return false;
    FSFILE *file = FSfopen(name, FS_APPEND);    // creates the file if needed
    if (file == NULL)
        return false;
    bool written = FSfwrite(text, 1, length, file) == length;
    // Closing writes the file's new length to the stick: until then the new
    // rows are not part of the file.
    return FSfclose(file) == 0 && written;
}

// Files only: no folders, and not the stick's name (its volume label).
#define FILE_ATTRIBUTES (ATTR_READ_ONLY | ATTR_HIDDEN | ATTR_SYSTEM | ATTR_ARCHIVE)

// Copies the name FindFirst() or FindNext() found, e.g. "20261218.CSV".
static void CopyFoundName(char name[CSV_NAME_SIZE]) {
    uint8_t i = 0;
    for (; i < CSV_NAME_SIZE - 1 && found.filename[i]; i++)
        name[i] = found.filename[i];
    name[i] = '\0';
}

bool StorageFs_FirstFile(char name[CSV_NAME_SIZE]) {
    if (!mounted || FindFirst("*.CSV", FILE_ATTRIBUTES, &found) != 0)
        return false;
    CopyFoundName(name);
    return true;
}

bool StorageFs_NextFile(char name[CSV_NAME_SIZE]) {
    if (!mounted || FindNext(&found) != 0)
        return false;
    CopyFoundName(name);
    return true;
}

bool StorageFs_ReadLines(const char *name, void (*line)(const char *text)) {
    char piece[32];             // read in pieces: one FSfread() per byte is slow
    char text[64];              // one line; a longer one is cut short
    uint8_t n = 0;
    size_t got;
    if (!mounted)
        return false;
    FSFILE *file = FSfopen(name, FS_READ);
    if (file == NULL)
        return false;
    while ((got = FSfread(piece, 1, sizeof piece, file)) > 0)
        for (size_t i = 0; i < got; i++) {
            if (n < sizeof text - 1)
                text[n++] = piece[i];
            if (piece[i] == '\n') {             // a whole line, ending included
                text[n] = '\0';
                line(text);
                n = 0;
            }
        }
    if (n > 0) {                                // a last line with no ending
        text[n] = '\0';
        line(text);
    }
    bool whole = FSfeof(file);                  // false: reading stopped early
    FSfclose(file);
    return whole;
}

// The USB host reports some events to the application. For a stick, the
// only one that matters is its request for power, which is granted.
// StorageFs_Service() notices a stick coming in or going out by itself.
BOOL USB_ApplicationEventHandler(BYTE address, USB_EVENT event, void *data, DWORD size) {
    (void)address;
    (void)data;
    (void)size;
    switch (event) {
    case EVENT_VBUS_REQUEST_POWER:      // a stick asks for power: grant it
    case EVENT_VBUS_RELEASE_POWER:      // it was pulled out
    case EVENT_HUB_ATTACH:              // the rest just mean "no stick to use"
    case EVENT_UNSUPPORTED_DEVICE:
    case EVENT_CANNOT_ENUMERATE:
    case EVENT_CLIENT_INIT_ERROR:
    case EVENT_OUT_OF_MEMORY:
    case EVENT_UNSPECIFIED_ERROR:
        return TRUE;
    default:
        return FALSE;
    }
}
