/* StorageFs.h - the file operations Storage needs
 *
 * Storage.c reaches the USB stick only through these eight functions, so the
 * same Storage code runs on the board (StorageFs.c, over Microchip's MDD File
 * System) and in laptop tests (tests/host/fake_fs.c, files in memory).
 *
 * Names are 8.3 file names such as "20261218.CSV", all in the stick's
 * LUXLOG folder: the functions here pick that folder themselves.
 */
#ifndef STORAGEFS_H
#define STORAGEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "Csv.h"        // CSV_NAME_SIZE

// Starts the USB host. Called once by Storage_Init().
void StorageFs_Init(void);

// Called on every pass of the main loop: keeps the USB host running and
// mounts a stick that has just been plugged in.
void StorageFs_Service(void);

// True while a stick is mounted and can be written.
bool StorageFs_Ready(void);

// True if the file is on the stick.
bool StorageFs_Exists(const char *name);

// Adds length bytes of text to the end of the file, creating it if needed,
// and closes it again before returning. False if it could not be written.
bool StorageFs_Append(const char *name, const char *text, uint16_t length);

// The files on the stick, one name at a time: FirstFile starts the list and
// NextFile continues it. Both return false when there are no more.
bool StorageFs_FirstFile(char name[CSV_NAME_SIZE]);
bool StorageFs_NextFile(char name[CSV_NAME_SIZE]);

// Calls line() for each line of the file, line ending included. False if the
// file could not be read.
bool StorageFs_ReadLines(const char *name, void (*line)(const char *text));

#endif /* STORAGEFS_H */
