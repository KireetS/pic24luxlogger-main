/* FAKE of Microchip's file system (FSIO): the calls StorageFs.c makes, with
 * the same signatures. The functions are in tests/test_storage_fs.c.
 */
#ifndef FAKE_FSIO_H
#define FAKE_FSIO_H

#include "../USB/usb.h"

#define FS_READ        "r"
#define FS_APPEND      "a"
#define ATTR_READ_ONLY 0x01
#define ATTR_HIDDEN    0x02
#define ATTR_SYSTEM    0x04
#define ATTR_ARCHIVE   0x20

typedef struct FSFILE FSFILE;
typedef struct { char filename[15]; int next; } SearchRec;

int     FSInit(void);
int     FSchdir(char *path);
int     FSmkdir(char *path);
FSFILE *FSfopen(const char *fileName, const char *mode);
int     FSfclose(FSFILE *file);
size_t  FSfread(void *ptr, size_t size, size_t n, FSFILE *file);
size_t  FSfwrite(const void *data, size_t size, size_t n, FSFILE *file);
int     FSfeof(FSFILE *file);
int     FindFirst(const char *fileName, unsigned int attr, SearchRec *rec);
int     FindNext(SearchRec *rec);

#endif /* FAKE_FSIO_H */
