#ifndef PLAZA_NUP_SCAN_H
#define PLAZA_NUP_SCAN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAZA_NUP_PATH_MAX 1024u
#define PLAZA_NUP_DEFAULT_DEPTH 32u
#define PLAZA_NUP_DEFAULT_ENTRY_LIMIT 100000u

typedef enum {
    PLAZA_NUP_HEADER_V1, /* Recognized bounded superblock only; NOT a verified archive/game. */
    PLAZA_NUP_MALFORMED,
    PLAZA_NUP_UNSUPPORTED,
    PLAZA_NUP_READ_ERROR,
    PLAZA_NUP_SPLIT_UNVERIFIED
} PlazaNupKind;
typedef enum {
    PLAZA_NUP_RUNNING,
    PLAZA_NUP_COMPLETE,
    PLAZA_NUP_PARTIAL,
    PLAZA_NUP_LIMIT,
    PLAZA_NUP_CANCELLED
} PlazaNupProgress;

typedef struct {
    const char *path; /* Borrowed until callback returns. Never launch this path. */
    uint64_t size_bytes;
    PlazaNupKind kind;
} PlazaNupCandidate;
typedef struct {
    uint64_t entries_seen;
    uint64_t directories_opened;
    uint64_t candidates;
    uint64_t skipped_links;
    uint64_t excluded;
    uint64_t skipped_depth_or_path;
    uint64_t io_errors;
    int first_errno;
} PlazaNupStats;
typedef struct {
    unsigned max_depth; /* 0 => default; clamped to 32. */
    uint64_t max_entries; /* 0 => default; clamped to 100000. */
    bool (*exclude)(const char *path, bool is_directory, void *arg);
    void (*candidate)(const PlazaNupCandidate *candidate, void *arg);
    void *arg; /* Callbacks may copy data, but must not re-enter/destroy scanner. */
} PlazaNupOptions;
typedef struct PlazaNupScan PlazaNupScan;

/* Root should be sdmc:/ on console; caller must use an existing trusted root. */
PlazaNupScan *plazaNupBegin(const char *root, const PlazaNupOptions *options);
/* Incremental bounded filesystem steps; clamp budget to 256, 0 does no work.
   Main-thread ticks avoid thread dependencies; filesystem latency itself is not bounded. */
PlazaNupProgress plazaNupStep(PlazaNupScan *scan, unsigned budget);
PlazaNupStats plazaNupStats(const PlazaNupScan *scan);
/* Standard BreRun save/profile trees are never scanned by Plaza. */
bool plazaNupExcludeBackendData(const char *path,bool is_directory,void *arg);
void plazaNupCancel(PlazaNupScan *scan);
void plazaNupDestroy(PlazaNupScan *scan);

#ifdef __cplusplus
}
#endif
#endif
