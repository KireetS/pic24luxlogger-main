/* tests/test_storage_fs.c - unit tests for StorageFs.c, run on a laptop:
 *
 *   gcc -Wall -I tests/host/fake_mla -I tests/host -o test_storage_fs tests/test_storage_fs.c && ./test_storage_fs
 *
 * Microchip's USB stack and file system are replaced by the fakes below and in
 * tests/host/fake_mla/, so this checks what StorageFs.c itself does: when it
 * mounts, that it closes what it wrote, and how it splits a file into lines.
 */
#include <stdio.h>
#include <string.h>
#include "../StorageFs.c"

// --- the fake stick ---------------------------------------------------------
struct FSFILE {
    char   name[CSV_NAME_SIZE];
    char   text[256];
    size_t length, at;
    int    open;
};
static struct FSFILE files[4];
static int fileCount;
static int stickIn, mountWorks, writeWorks;
static int readFailsAt;                 // a read error at this position, -1 for none
static int folderMade, inFolder, mountCalls;

void FakeUsbTasks(void) {
}

BYTE USBHostMSDSCSIMediaDetect(void) {
    return (BYTE)stickIn;
}

int FSInit(void) {
    mountCalls++;
    inFolder = 0;                       // a mount starts in the root folder
    return mountWorks;
}

int FSchdir(char *path) {
    if (strcmp(path, "LUXLOG") != 0 || !folderMade)
        return -1;
    inFolder = 1;
    return 0;
}

int FSmkdir(char *path) {
    if (strcmp(path, "LUXLOG") != 0 || folderMade)
        return -1;
    folderMade = 1;
    return 0;
}

static struct FSFILE *Find(const char *name) {
    for (int i = 0; i < fileCount; i++)
        if (strcmp(files[i].name, name) == 0)
            return &files[i];
    return NULL;
}

FSFILE *FSfopen(const char *name, const char *mode) {
    struct FSFILE *f = inFolder ? Find(name) : NULL;
    if (!f) {
        if (!inFolder || mode[0] != 'a' || fileCount == 4)
            return NULL;
        f = &files[fileCount++];
        snprintf(f->name, sizeof f->name, "%s", name);
    }
    f->at = mode[0] == 'a' ? f->length : 0;
    f->open = 1;
    return f;
}

int FSfclose(FSFILE *f) {
    f->open = 0;
    return 0;
}

size_t FSfwrite(const void *data, size_t size, size_t n, FSFILE *f) {
    if (!writeWorks || f->at + size * n > sizeof f->text)
        return 0;
    memcpy(f->text + f->at, data, size * n);
    f->at += size * n;
    f->length = f->at;
    return n;
}

size_t FSfread(void *ptr, size_t size, size_t n, FSFILE *f) {
    size_t wanted = size * n;
    if (readFailsAt >= 0 && f->at >= (size_t)readFailsAt)
        return 0;
    if (wanted > f->length - f->at)
        wanted = f->length - f->at;
    memcpy(ptr, f->text + f->at, wanted);
    f->at += wanted;
    return wanted / size;
}

int FSfeof(FSFILE *f) {
    return f->at == f->length;
}

int FindNext(SearchRec *rec) {
    if (!inFolder || rec->next >= fileCount)
        return -1;
    snprintf(rec->filename, sizeof rec->filename, "%s", files[rec->next++].name);
    return 0;
}

int FindFirst(const char *pattern, unsigned int attr, SearchRec *rec) {
    (void)pattern;
    (void)attr;
    rec->next = 0;
    return FindNext(rec);
}

// --- the tests --------------------------------------------------------------
static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static void Start(void) {       // a new stick, plugged in, not yet mounted
    memset(files, 0, sizeof files);
    fileCount = 0;
    stickIn = mountWorks = writeWorks = 1;
    readFailsAt = -1;
    folderMade = inFolder = mountCalls = 0;
    StorageFs_Init();
}

static void Passes(int times) {             // of the main loop
    while (times-- > 0)
        StorageFs_Service();
}

static void TestMountsOncePerStick(void) {
    Start();
    stickIn = 0;
    Passes(3);
    CHECK(!StorageFs_Ready() && mountCalls == 0);
    stickIn = 1;
    Passes(500);
    CHECK(StorageFs_Ready() && mountCalls == 1);
    CHECK(folderMade && inFolder);          // LUXLOG made on a new stick
    stickIn = 0;
    Passes(1);
    CHECK(!StorageFs_Ready());
    stickIn = 1;
    Passes(1);
    CHECK(StorageFs_Ready() && mountCalls == 2 && inFolder);
}

static void TestUnreadableStickIsRetriedLater(void) {
    Start();
    mountWorks = 0;                         // e.g. formatted as exFAT
    Passes(1);
    CHECK(!StorageFs_Ready() && mountCalls == 1);
    Passes(RETRY_PASSES);
    CHECK(mountCalls == 1);                 // left alone for a while
    Passes(1);
    CHECK(mountCalls == 2);
    stickIn = 0;                            // swapped for a good one:
    Passes(1);
    stickIn = mountWorks = 1;
    Passes(1);
    CHECK(StorageFs_Ready() && mountCalls == 3);   // ...which is tried at once
}

static void TestAppend(void) {
    Start();
    CHECK(!StorageFs_Append("20261218.CSV", "a\r\n", 3));   // not mounted yet
    Passes(1);
    CHECK(!StorageFs_Exists("20261218.CSV"));
    CHECK(StorageFs_Append("20261218.CSV", "a\r\n", 3));
    CHECK(StorageFs_Append("20261218.CSV", "b\r\n", 3));
    CHECK(StorageFs_Exists("20261218.CSV"));
    CHECK(files[0].length == 6 && memcmp(files[0].text, "a\r\nb\r\n", 6) == 0);
    CHECK(!files[0].open);                  // closed after every write
    writeWorks = 0;                         // a full or protected stick
    CHECK(!StorageFs_Append("20261218.CSV", "c\r\n", 3));
    CHECK(!files[0].open);
}

static void TestListFiles(void) {
    char name[CSV_NAME_SIZE];
    Start();
    CHECK(!StorageFs_FirstFile(name));      // not mounted
    Passes(1);
    CHECK(!StorageFs_FirstFile(name));      // no files yet
    StorageFs_Append("20261218.CSV", "x", 1);
    StorageFs_Append("20261219.CSV", "x", 1);
    CHECK(StorageFs_FirstFile(name) && strcmp(name, "20261218.CSV") == 0);
    CHECK(StorageFs_NextFile(name) && strcmp(name, "20261219.CSV") == 0);
    CHECK(!StorageFs_NextFile(name));
}

static char lines[6][80];
static int lineCount;

static void Keep(const char *line) {
    if (lineCount < 6)
        snprintf(lines[lineCount++], sizeof lines[0], "%s", line);
}

static void Write(const char *name, const char *text) {
    StorageFs_Append(name, text, (uint16_t)strlen(text));
}

static void TestReadLines(void) {
    Start();
    Passes(1);
    // Longer than the 32-byte pieces it is read in, and no ending on the last line.
    Write("20261218.CSV", "time,lux,saturated\r\n08:00:00,312,0\r\n08:01:00,315,0\r\nlast");
    lineCount = 0;
    CHECK(StorageFs_ReadLines("20261218.CSV", Keep));
    CHECK(lineCount == 4);
    CHECK(strcmp(lines[0], "time,lux,saturated\r\n") == 0);
    CHECK(strcmp(lines[1], "08:00:00,312,0\r\n") == 0);
    CHECK(strcmp(lines[2], "08:01:00,315,0\r\n") == 0);
    CHECK(strcmp(lines[3], "last") == 0);
    readFailsAt = 32;                       // the stick is pulled out mid-read
    CHECK(!StorageFs_ReadLines("20261218.CSV", Keep));
    readFailsAt = -1;
    CHECK(!StorageFs_ReadLines("20270101.CSV", Keep));      // no such file

    // A line too long for the buffer is cut, and the next one is still whole.
    Write("20261219.CSV", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\nok\n");
    lineCount = 0;
    CHECK(StorageFs_ReadLines("20261219.CSV", Keep));
    CHECK(lineCount == 2 && strlen(lines[0]) == 63 && strcmp(lines[1], "ok\n") == 0);
}

int main(void) {
    TestMountsOncePerStick();
    TestUnreadableStickIsRetriedLater();
    TestAppend();
    TestListFiles();
    TestReadLines();
    if (failures == 0)
        printf("StorageFs tests: all passed\n");
    return failures ? 1 : 0;
}
