# corBase - Core Utilities Library

The foundation every other library of the stack stands on: string, file and time
helpers, the error stack, and the **library log** - the callback through which a
library reaches the log of the executable it runs in.

## Where it comes from

corBase is **kbase** under the cor prefix, copied, not forked: kbase itself is
untouched and keeps serving its own users.

The renames: every `k*` function → `cor*` (`kFileRead` → `corFileRead`,
`kStringSplit` → `corStringSplit`, `kTimeGet` → `corTimeGet`, ...), the files with
them; `KErrorStack` → `CorErrorStack` (and `kError*` → `corError*`); the macros
`K_VEC_SIZE`/`K_MAX`/`K_MIN`/`K_FT`/`K_SET` → `COR_*`; `KBool`/`KTRUE`/`KFALSE` →
`bool`/`true`/`false`, so `kTypes.h` is gone. The tools (`atoh`, `atoi`, `htoa`,
`htoi`, `itoh`) keep their names. Left behind: `kStringInList.h`, declared but never
implemented, the `scripts/` of the k-lib era, and a test that tested its own copy
of `kStringSplit`.

The one redesign is the library log. kbase had two mechanisms, neither working: the
`KLOG_*` macros called a `kjLogFunction` that did not exist (they compiled only with
`K_LOG_ON`), and `kInit()`, which set the `kLogFunction` pointer, was never called -
so no library line ever reached a log. `kBasicLog`'s `KBL_*` were bare `printf`s,
which never reach the executable's log file either. corBase has ONE mechanism: the
`COR_LIB_*` macros and `corBaseInit()` (see [Library log](#library-log-corliblogh)).

## Features

- **String utilities** - Split, sort, replace, join, search
- **File operations** - Read files, extract suffixes, get program name
- **Time functions** - Get time, calculate diffs, accumulate durations
- **Error stack** - Collect and report errors with file/line/function context
- **Library log** - `COR_LIB_*` macros that hand each line to the executable's log

## API Reference

### Macros (corMacros.h)

```c
COR_VEC_SIZE(a) // Get array size in items
COR_MAX(a, b)   // Maximum of two values
COR_MIN(a, b)   // Minimum of two values
COR_FT(b)       // bool to "true"/"false" string
COR_SET(b)      // bool to "set"/"unset" string
```

### String Functions

#### corStringSplit

```c
int corStringSplit(char* s, char delimiter, char** sVec, int sVecLen);
```

Splits string into vector of substrings by delimiter. **In-place operation** - replaces delimiters with null terminators. Returns number of items.
Two delimiters in a row have an empty item between them; one at the end, an empty item after it. Items past `sVecLen` are dropped.

```c
char str[] = "a,b,c";
char* parts[10];
int count = corStringSplit(str, ',', parts, 10);
// count=3, parts[0]="a", parts[1]="b", parts[2]="c"
```

#### corStringSort

```c
void corStringSort(char* s);
```

Sorts characters within a string alphabetically (in-place).

#### corStringReplace

```c
char* corStringReplace(const char* in, const char* replace, const char* with,
                       char* out, int outLen);
```

Replaces all occurrences of substring. Returns pointer to output buffer.

#### corStringArrayJoin

```c
void corStringArrayJoin(char* output, int outputLen, char** stringV,
                        int vecItems, const char* separator);
```

Joins array of strings with separator.

#### corStringArrayLookup

```c
int corStringArrayLookup(char** stringV, int vecItems, const char* needle);
```

Linear search for string in array. Returns index or -1 if not found.

#### corStrEq

```c
bool corStrEq(const char* s1, const char* s2);
```

String equality comparison. Returns true if equal.

#### corCharCount

```c
int corCharCount(char* haystack, char needle);
```

Counts occurrences of character in string.

#### corCharChecksum

```c
char corCharChecksum(void* buf, int bufLen);
```

Computes simple checksum (sum of bytes) of buffer.

### File Functions

#### corFileRead

```c
int corFileRead(char* base, char* relPath, char** bufP, int* bufLenP);
```

Reads entire file into allocated buffer. Returns 0 on success.

#### corFileSuffixExtract

```c
char* corFileSuffixExtract(char* fileName, int len, bool destructive);
```

Extracts file extension from filename; NULL if it has none (a dot in a directory, or starting a hidden file's name, is not one).

#### corProgName

```c
char* corProgName(char* argv0);
```

Extracts program name from argv[0], stripping directory path. No allocation needed.

### Float Functions

#### corFloatTrim

```c
void corFloatTrim(char* floatString, double d);
```

Converts double to string: at most 9 decimals, trailing zeros removed. "14.12300" becomes "14.123". 1e21 and more, and
what 9 decimals cannot show (1e-12), with an exponent.
inf, -inf and NaN have no JSON rendering and become "null".

### Time Functions

#### corTimeGet

```c
int corTimeGet(struct timespec* tP);
```

Gets current time using `CLOCK_REALTIME`.

#### corTimeDiff

```c
void corTimeDiff(struct timespec* startP, struct timespec* endP,
                 struct timespec* diffP, float* fP);
```

Calculates time difference. Outputs as timespec and optionally as float (seconds).

#### corTimeAccumulate

```c
void corTimeAccumulate(struct timespec* accumulatedP, struct timespec* partP, float* fP);
```

Adds timespec to accumulator. Useful for measuring total elapsed time.

#### corTimeIso

```c
int corTimeIso(int64_t nsec, int fracDigits, bool trim, char* buf);
```

Epoch nanoseconds as ISO 8601 UTC, `YYYY-MM-DDTHH:MM:SS[.f...]Z`. `fracDigits` (0-9) fraction digits
are kept, the rest truncated; `trim` drops trailing zeros; a zero fraction is left out, `.` included.
`buf` holds 31 bytes. Returns the length.

### More String and File Functions

```c
bool  corStringInArray(const char* s, char** v);                     // corStringInArray.h - v NULL-terminated; false on NULL input
char* corSizeText(uint64_t bytes, char* buf, int bufSize);           // corSizeText.h - "4096 MiB", "64 KiB", "512 B": whole units, rounded down, up to MiB
int   corFileReadInto(const char* path, char* buf, int bufSize);     // corFileReadInto.h - a small file (/proc, /sys) into buf, NUL-terminated; bytes read or -1
uint32_t corCrc32c(uint32_t crc, const void* buf, size_t len);       // corCrc32c.h - CRC-32C, from crc (0 to start); the CPU instruction where there is one
int   corBase64UrlDecode(const char* in, int len, unsigned char* out);   // corBase64UrlDecode.h - base64url (RFC 4648 § 5), padding optional; bytes decoded, -1: not base64url
```

### Credentials in Logs

```c
bool  corHeaderIsCredential(const char* name);                       // corHeaderIsCredential.h
char* corUriPasswordMask(const char* uri, char* buf, int bufSize);   // corUriPasswordMask.h
```

`corHeaderIsCredential` is true for Authorization, Proxy-Authorization, Cookie, Set-Cookie, X-Auth-Token
and Fiware-Token, in any case. It allocates nothing and calls no library function, so a signal handler may
call it. `corUriPasswordMask` writes the URI with its password as `***`
(`mongodb://user:***@host:27017/`); a URI without a password is copied as it is, `NULL` is `""`, the
result is cut to `bufSize - 1` bytes. Returns `buf`.

### Process

```c
int      corCpuCount(void);       // corCpuCount.h - the CPUs this process may run on: affinity mask and cgroup CPU quota, at least 1
int      corOpenFilesLimit(int wanted);  // corOpenFilesLimit.h - the limit on open files raised to wanted, at most to the hard limit; the limit then
uint64_t corMemoryLimit(void);    // corMemoryLimit.h - the cgroup memory limit in bytes (the smallest on the way to the root), 0: none
int      corDaemonize(void);      // corDaemonize.h - fork, setsid, chdir("/"), stdio on /dev/null
```

`corMalloc`, `corCalloc`, `corRealloc` and `corStrdup` (corMemory.h) are malloc, calloc, realloc and strdup until
`corMemoryWaitSet(maxMs, huge, giveUp)` is called. From then on an allocation that fails is tried again for up to `maxMs`
milliseconds, and `corMemoryShort()` is true meanwhile: a server then takes no new work, and the requests it has end and
free theirs. One of more than `huge` bytes is NULL at once. After `maxMs`, `giveUp` is called - a server logs and ends there.

`corDaemonize` returns 0 in the detached process and -1 if a step failed; the parent exits (0). Call it
before the first thread is created - a fork copies only the calling thread.

### Coroutines (corCo.h, corCoLoop.h)

A coroutine runs a function on a stack of its own and can stop half way and be resumed later, on the
thread that created it. Each stack is 256 KiB of address space (`MAP_NORESERVE`, a guard page below it),
from a per-thread pool. The switch saves the callee-saved registers and the stack pointer (x86-64 and
aarch64).

```c
CorCo* corCoCreate(CorCoFunction fn, void* arg);   // not run yet; NULL when out of memory
bool   corCoResume(CorCo* coP);                    // until it yields or ends; true when it ended (coP is gone)
void   corCoYield(void);                           // back to whoever resumed it; outside a coroutine: nothing
CorCo* corCoCurrent(void);                         // NULL on the thread's own stack
void   corCoDestroy(CorCo* coP);                   // one that will never be resumed
void   corCoUserDataSet(CorCo* coP, void* dataP);
void*  corCoUserData(CorCo* coP);
size_t corCoStackSize(void);
```

`corCoLoop` runs coroutines on an epoll loop: a coroutine waiting for a socket hands it to the loop's
epoll and yields, and the loop resumes it when the socket is ready or its time is up.

```c
// The loop's side
void corCoLoopInit(int epollFd);                     // once, on the loop's thread
int  corCoLoopTimeoutMs(void);                       // the epoll_wait timeout: the nearest deadline, -1 none
bool corCoLoopEvent(void* ptr, uint32_t events);     // every event: true if it was a waiting coroutine's
void corCoLoopExpire(void);                          // after the events: the coroutines whose time is up
void corCoLoopResume(void* coP);
void corCoLoopResumeHookSet(void (*hook)(void));     // called each time a coroutine gives control back
void corCoLoopCancel(void);                          // the loop is stopping: every wait ends
bool corCoLoopPending(void);                         // a coroutine is still to be resumed

// The coroutine's side
int  corCoLoopWait(int fd, short events, int timeoutMs, short* reventsP);   // as poll() on one fd; -1 ECANCELED: the loop is stopping
int  corCoLoopPark(void** handleP, int timeoutMs);   // 1 woken, 0 timed out, -1 not in a loop's coroutine
void corCoLoopWake(void* handle);                    // on the loop's thread; twice is once
void corCoBlocking(void (*fn)(void*), void* arg);    // fn on a thread of its own while the loop goes on
```

Never wait or yield with a lock held: another coroutine of the thread that wants the lock would wait for
ever. coraine's doc/coroutines.md describes how the broker uses them.

### Error Handling

#### Data Structures

```c
typedef struct CorErrorItem {
    const char* file;
    int         line;
    const char* function;
    int         code;
    const char* title;
    const char* where;
    const char* detail;
} CorErrorItem;

typedef struct CorErrorStack {
    CorErrorItem* errorV;
    int         errorSize;
    int         ix;            // current index in errorV
    int         errorCounter;  // the number of error stacks produced
} CorErrorStack;
```

#### Functions

```c
void corErrorInit(CorErrorStack* esP, int maxErrorItems);
corErrorPush(esP, code, title, where, detail);   // a macro: corErrorPushFunction with __FILE__, __LINE__, __FUNCTION__
void corErrorFlushToScreen(CorErrorStack* esP);
void corErrorFree(CorErrorStack* esP);
```

### Library log (corLibLog.h)

A library cannot know where its executable logs, so it never logs itself: every
line goes to the log function the executable hands to `corBaseInit()`.

```c
typedef void (*CorLibLogFunction)(const char* fileName, int lineNo, const char* functionName,
                                  char type, int aux, const char* format, ...);

void corBaseInit(CorLibLogFunction logFunction);   // corBaseInit.h
```

The signature is corLog's `corLogOut`, so an executable that logs with corLog calls
`corBaseInit(corLogOut)`. `type` is `'E'`, `'W'`, `'I'`, `'V'`, `'T'` or `'X'`;
`aux` is the trace level for `'T'`, the exit code for `'X'`, `-1` otherwise.

```c
COR_LIB_E(fmt, ...)              // Error
COR_LIB_W(fmt, ...)              // Warning
COR_LIB_I(fmt, ...)              // Info
COR_LIB_V(fmt, ...)              // Verbose
COR_LIB_T(level, fmt, ...)       // Trace, with its trace level
COR_LIB_X(exitCode, fmt, ...)    // Error, then exit(exitCode)
COR_LIB_RE(retVal, fmt, ...)     // Error, then return retVal
COR_LIB_RVE(fmt, ...)            // Error, then return (void function)
```

Before `corBaseInit()` a line takes `corLibLogFallback`: errors, warnings and exits
go to stderr (option parsing runs before any log file exists, and its errors must
still be seen), everything else is dropped.

**Trace levels** are the executable's number space, shared by every library: each
library takes its own range (corJson and corTree 50-66, corRest 100-149, corJsonld 150-199,
corNgsild 200-240, corAlloc 300-303; coraine's own start at 400).

## Building

```bash
make          # Build the library and the tools
make clean    # Remove build artifacts
make install  # Build, and copy the tools to bin/
```

## Unit tests

```bash
make test             # build and run them: obj/<build>/corBaseTest
make test T=corCo     # only those with the text in their name (<file>.<test>); several: T="corCo corTime"
make test-san         # under the address and undefined-behaviour sanitizers
make test-valgrind    # under valgrind: an error or a leak fails the test it is in
make coverage         # the lines of each source file, and how many of them the tests ran
make arm64-test       # built for aarch64, run under QEMU
```

One file per source file, `test/<source>Test.c`:

```c
COR_TEST(emptyItems)
{
  char  s[] = "a,,b";
  char* v[8];

  COR_CHECK_INT(corStringSplit(s, ',', v, 8), 3);
  COR_CHECK_STR(v[1], "");
}
```

`COR_CHECK` (a condition), `COR_CHECK_INT` and `COR_CHECK_STR` (what it is, what it should be) print the line and both
values when they fail, and the test goes on. A test registers itself, and runs in a process of its own: one that crashes
or hangs fails alone. For gdb, `obj/debug/corBaseTest -n <test>` runs it in the program's own process.

What does not fail by itself is made to: `test/mocks.h` lists the system's functions that a test can replace, one
`COR_MOCK` line each. The linker (`--wrap`) sends the library's calls to the mock, so the library's code stays as it is.
Until a test sets one, and after the test, the function is the system's own. Linux only.

```c
static void* noMemory(size_t size) { return NULL; }

COR_TEST(noRoomForAnother)
{
  mallocMock = noMemory;
  COR_CHECK(corCoCreate(coNothing, NULL) == NULL);
}
```

The runner (`corUnitTest.h`, `corUnitTest.c`) is for every cor library: its test program is its `test/*Test.c` and
`../corBase/corUnitTest.c`. It is in no library archive.

The words in `test/corCollateVectors.h` are in the order ICU gives them, written by `test/tools/collateVectors.c`; the
test needs no ICU.

CI (`.github/workflows/ci.yml`) runs all of this for every pull request, on x86-64 and ARM, and the tests on macOS.

## Usage Example

```c
#include "corBase/corProgName.h"
#include "corBase/corStringSplit.h"
#include "corBase/corFileRead.h"
#include "corBase/corTime.h"

int main(int argc, char* argv[])
{
    // Get program name
    char* progName = corProgName(argv[0]);

    // Split a string
    char str[] = "one:two:three";
    char* parts[10];
    int count = corStringSplit(str, ':', parts, 10);

    // Read a file
    char* content;
    int len;
    if (corFileRead("/etc", "hostname", &content, &len) == 0) {
        printf("Hostname: %s\n", content);
        free(content);
    }

    // Measure time
    struct timespec start, end, diff;
    float elapsed;
    corTimeGet(&start);
    // ... do work ...
    corTimeGet(&end);
    corTimeDiff(&start, &end, &diff, &elapsed);
    printf("Elapsed: %.3f seconds\n", elapsed);

    return 0;
}
```

## Design Philosophy

- **No unnecessary allocation** - Functions like `corStringSplit` and `corProgName` avoid malloc
- **In-place operations** - String functions modify input buffers where appropriate
- **C standard library conventions** - NULL checks omitted in performance-critical functions
- **Macro-based logging** - the macros capture file/line/function; the executable decides where the line goes

## License

[Apache 2.0](LICENSE) &copy; 2016-2026 Ken Zangelin
