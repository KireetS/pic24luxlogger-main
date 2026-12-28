/* StorageFs.c - the file operations Storage needs, on the USB stick
 *
 * PLACEHOLDER: it always reports that no stick is in. Storage then keeps
 * every reading in the Logger's RAM buffer, exactly as before, and the
 * firmware builds without Microchip's library.
 *
 * The real version needs the legacy MLA v2013-06-15 copied into the project
 * (see Getting Started in the README): its USB Host MSD driver finds the
 * stick and its MDD File System reads and writes FAT files. The MLA's USB
 * host demos show the pattern to follow; check every name against them:
 *   Init      USBInitialize(0)
 *   Service   USBTasks(); once USBHostMSDSCSIMediaDetect() sees a stick,
 *             FSInit(), then FSmkdir/FSchdir to the LUXLOG folder
 *   Exists    FSfopen(name, "r"), then FSfclose
 *   Append    FSfopen(name, "a"), FSfwrite, FSfclose
 *   FirstFile FindFirst("*.CSV", ...), NextFile FindNext(...)
 *   ReadLines FSfopen(name, "r"), FSfread in pieces, split at each '\n'
 */
#include "StorageFs.h"

void StorageFs_Init(void) {
}

void StorageFs_Service(void) {
}

bool StorageFs_Ready(void) {
    return false;
}

bool StorageFs_Exists(const char *name) {
    (void)name;
    return false;
}

bool StorageFs_Append(const char *name, const char *text, uint16_t length) {
    (void)name;
    (void)text;
    (void)length;
    return false;
}

bool StorageFs_FirstFile(char name[CSV_NAME_SIZE]) {
    (void)name;
    return false;
}

bool StorageFs_NextFile(char name[CSV_NAME_SIZE]) {
    (void)name;
    return false;
}

bool StorageFs_ReadLines(const char *name, void (*line)(const char *text)) {
    (void)name;
    (void)line;
    return false;
}
