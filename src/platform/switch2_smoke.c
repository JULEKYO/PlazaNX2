/* SPDX-License-Identifier: ISC
 * Clean rewrite native smoke: actual libounce console and HID adapter.
 * Explicitly not a production launcher or a loader replacement. */
#include <switch.h>
#ifndef __SWITCH2__
#error "Build this adapter with official Switch 2 libounce"
#endif
#include <inttypes.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>
#include "session.h"

#define CONFIG_ROOT "sdmc:/switch/Plaza-NX2"
#define CONFIG_DIR CONFIG_ROOT "/config"
#define PAGE_LINES 8u

/* Only the app's own directory is created. No loader, game, or save edits. */
static bool ensure_directory(const char *path) {
    if (mkdir(path, 0777) != 0 && errno != EEXIST) return false;
    struct stat s;
    return stat(path, &s) == 0 && S_ISDIR(s.st_mode);
}
static const char *scan_status(PlzScanState state) {
    switch (state) {
        case PLZ_SCAN_ACTIVE: return "Scanning";
        case PLZ_SCAN_DONE: return "Complete";
        case PLZ_SCAN_PARTIAL: return "Partial: errors or depth limit";
        case PLZ_SCAN_CAPPED: return "Capped";
        case PLZ_SCAN_CANCELLED: return "Cancelled";
    }
    return "Unknown";
}
static const char *config_status(PlzConfigResult result) {
    switch (result) {
        case PLZ_CONFIG_OK: return "Loaded";
        case PLZ_CONFIG_BACKUP: return "Recovered in memory from backup";
        case PLZ_CONFIG_MISSING: return "No saved configuration";
        case PLZ_CONFIG_INVALID: return "Invalid; left unchanged";
        case PLZ_CONFIG_IO: return "Unavailable; read-only session";
        case PLZ_CONFIG_CAPACITY: return "Capacity mismatch; left unchanged";
        case PLZ_CONFIG_NO_MEMORY: return "Insufficient memory; left unchanged";
    }
    return "Unknown";
}
static void render(PlzSession *session, size_t selected, bool dir_ok) {
    consoleClear();
    puts("Plaza-NX2 | REWRITE NATIVE SMOKE");
    puts("Read-only discovery. Not a game launcher.");
    puts("D-pad Up/Down: list   X: rescan   +: return");
    if (!dir_ok)
        puts("Config directory unavailable; no configuration writes.");
    if (!session) {
        puts("Session could not start. Press + to return.");
        return;
    }
    PlzLibrary *lib = plz_session_library(session);
    PlzScanStats stats = plz_session_scan_stats(session);
    printf("Scan: %s\n", scan_status(plz_session_scan_state(session)));
    printf("Visited %" PRIu64 " | candidates %" PRIu64 " | errors %" PRIu64 "\n",
           stats.visited, stats.candidates, stats.errors);
    printf("Excluded %" PRIu64 " | depth skipped %" PRIu64 "\n",
           stats.excluded, stats.depth_skipped);
    printf("Config: %s\n", config_status(plz_session_load_status(session)));
    size_t count = plz_entry_count(lib);
    printf("Recognized entries: %zu / %u\n", count, PLZ_LIBRARY_MAX);
    const size_t start = (selected / PAGE_LINES) * PAGE_LINES;
    for (size_t i = start; i < count && i < start + PAGE_LINES; ++i) {
        const PlzEntry *entry = plz_entry_at(lib, i);
        if (!entry) continue;
        printf("%c [%s] %.45s%s%s\n", i == selected ? '>' : ' ',
               entry->kind == PLZ_HOME_BREW ? "NRO" : "NUP inventory",
               entry->name, entry->favourite ? " *" : "", entry->hidden ? " (hidden)" : "");
    }
    if (count) {
        const PlzEntry *entry = plz_entry_at(lib, selected);
        if (entry) {
            printf("\nSelected: %.65s\n", entry->path);
            if (entry->kind == PLZ_NUP_INVENTORY)
                puts("NUP recognition only; no launch interface verified.");
        }
    }
}
int main(void) {
    /* libounce exposes whether its console renderer actually initialized. */
    PrintConsole *console = consoleInit(NULL);
    if (!console || !console->consoleInitialised) {
        if (console) consoleExit(console);
        return 1;
    }
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);

    /* A missing switch directory isn't created by this smoke application:
     * it is already present for normal homebrew setups. */
    bool dir_ok = ensure_directory(CONFIG_ROOT) && ensure_directory(CONFIG_DIR);
    PlzSession *session = plz_session_new("sdmc:/", CONFIG_DIR, PLZ_LIBRARY_MAX);
    size_t selected = 0;
    bool redraw = true;
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 down = padGetButtonsDown(&pad);
        if (down & HidNpadButton_Plus) break;
        if (session) {
            if (down & HidNpadButton_X) {
                (void)plz_session_rescan(session);
                selected = 0;
                redraw = true;
            }
            if (plz_session_scan_state(session) == PLZ_SCAN_ACTIVE) {
                /* Bound directory work per frame. Actual storage latency is
                 * hardware-dependent; no FPS claim from this budget. */
                plz_session_tick(session, 4);
                redraw = true;
            }
            size_t count = plz_entry_count(plz_session_library(session));
            if (!count) selected = 0;
            else if (selected >= count) selected = count - 1;
            if ((down & HidNpadButton_Up) && selected) { --selected; redraw = true; }
            if ((down & HidNpadButton_Down) && selected + 1 < count) { ++selected; redraw = true; }
        }
        if (redraw) {
            render(session, selected, dir_ok);
            redraw = false;
        }
        consoleUpdate(console);
    }
    /* Stop any directory handles, free the actual session, then close
     * the display. Returning from main is the normal NRO loader path. */
    plz_session_free(session);
    consoleExit(console);
    return 0;
}
