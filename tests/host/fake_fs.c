/* tests/host/fake_fs.c - FAKE StorageFs for laptop tests: a stick in memory.
 *
 * Stands in for StorageFs.c so Storage.c runs on a laptop. A test can take
 * the stick out (fakeStickIn), make writes fail (fakeWritesFail), put files
 * on it (FakeFs_Put) and look at what was written (FakeFs_Text).
 */
#include <string.h>
#include "../../StorageFs.h"

#define FAKE_FILES     8
#define FAKE_FILE_SIZE 2048     // plenty for the tests; keeps the fake small

typedef struct {
    char     name[CSV_NAME_SIZE];
    char     text[FAKE_FILE_SIZE];
    uint16_t length;
} FakeFile;

FakeFile fakeFiles[FAKE_FILES];
uint8_t  fakeFileCount;
uint8_t  fakeListAt;        // where FirstFile/NextFile have got to
bool     fakeStickIn;
bool     fakeWritesFail;

// An empty stick, plugged in, that writes normally.
static inline void FakeFs_Reset(void) {
    memset(fakeFiles, 0, sizeof fakeFiles);
    fakeFileCount = 0;
    fakeListAt = 0;
    fakeStickIn = true;
    fakeWritesFail = false;
}

static inline FakeFile *FakeFs_Find(const char *name) {
    for (uint8_t i = 0; i < fakeFileCount; i++)
        if (strcmp(fakeFiles[i].name, name) == 0)
            return &fakeFiles[i];
    return NULL;
}

static inline void FakeFs_CopyName(char to[CSV_NAME_SIZE], const char *from) {
    uint8_t i = 0;
    for (; i < CSV_NAME_SIZE - 1 && from[i]; i++)
        to[i] = from[i];
    to[i] = '\0';
}

static inline FakeFile *FakeFs_Create(const char *name) {
    if (fakeFileCount == FAKE_FILES)
        return NULL;
    FakeFile *f = &fakeFiles[fakeFileCount++];
    FakeFs_CopyName(f->name, name);
    f->length = 0;
    f->text[0] = '\0';
    return f;
}

// Puts a file on the stick, as if another computer had written it.
static inline void FakeFs_Put(const char *name, const char *text) {
    FakeFile *f = FakeFs_Find(name);
    if (!f && !(f = FakeFs_Create(name)))
        return;                             // the fake stick is full
    f->length = (uint16_t)strlen(text);
    memcpy(f->text, text, f->length + 1u);
}

// What a file holds, or NULL if it is not on the stick.
static inline const char *FakeFs_Text(const char *name) {
    FakeFile *f = FakeFs_Find(name);
    return f ? f->text : NULL;
}

void StorageFs_Init(void) {
}

void StorageFs_Service(void) {
}

bool StorageFs_Ready(void) {
    return fakeStickIn;
}

bool StorageFs_Exists(const char *name) {
    return fakeStickIn && FakeFs_Find(name) != NULL;
}

bool StorageFs_Append(const char *name, const char *text, uint16_t length) {
    if (!fakeStickIn || fakeWritesFail)
        return false;
    FakeFile *f = FakeFs_Find(name);
    if (!f && !(f = FakeFs_Create(name)))
        return false;
    if (f->length + length >= FAKE_FILE_SIZE)
        return false;
    memcpy(f->text + f->length, text, length);
    f->length = (uint16_t)(f->length + length);
    f->text[f->length] = '\0';
    return true;
}

bool StorageFs_FirstFile(char name[CSV_NAME_SIZE]) {
    fakeListAt = 0;
    return StorageFs_NextFile(name);
}

bool StorageFs_NextFile(char name[CSV_NAME_SIZE]) {
    if (!fakeStickIn || fakeListAt >= fakeFileCount)
        return false;
    FakeFs_CopyName(name, fakeFiles[fakeListAt++].name);
    return true;
}

bool StorageFs_ReadLines(const char *name, void (*line)(const char *text)) {
    FakeFile *f = fakeStickIn ? FakeFs_Find(name) : NULL;
    if (!f)
        return false;
    char buffer[64];
    uint8_t n = 0;
    for (uint16_t i = 0; i < f->length; i++) {
        if (n < sizeof buffer - 1)
            buffer[n++] = f->text[i];
        if (f->text[i] == '\n') {           // a whole line, ending included
            buffer[n] = '\0';
            line(buffer);
            n = 0;
        }
    }
    if (n > 0) {                            // a last line with no ending
        buffer[n] = '\0';
        line(buffer);
    }
    return true;
}
