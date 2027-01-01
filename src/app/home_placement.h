/* SPDX-License-Identifier: ISC */
#ifndef PLZ_HOME_PLACEMENT_H
#define PLZ_HOME_PLACEMENT_H
#include "library_view.h"
#include "menu_view.h"
#define PLZ_HOME_SLOT_MAX 4352u
#define PLZ_HOME_EMPTY SIZE_MAX
#define PLZ_HOME_PLACEMENT_FILE "home-placement.v1"
typedef enum {PLZ_HOME_AUTOMATIC,PLZ_HOME_HYBRID,PLZ_HOME_MANUAL,PLZ_HOME_MODE_COUNT} PlzHomeMode;
typedef struct PlzHomePlacement PlzHomePlacement;
PlzHomePlacement*plz_home_placement_new(void);
void plz_home_placement_free(PlzHomePlacement*p);
PlzHomeMode plz_home_placement_mode(const PlzHomePlacement*p,PlzStyle style);
/* Mode changes are undoable. Automatic hides but does not erase stored positions.
 * One independent in-memory undo generation per style (not serialized). */
PlzResult plz_home_placement_set_mode(PlzHomePlacement*p,PlzStyle style,PlzHomeMode mode,const PlzLibraryView*home,const PlzLibrary*library);
/* Compact Home view row mapping; empty slots are SIZE_MAX. Manual reconciliation
 * reserves new discoveries by stable identity and reports changed for saving.
 * Hidden/moved apps retain dormant positions; deleted folders leave holes.
 * All visible entries remain reachable even at maximum slot capacity. */
bool plz_home_placement_build(PlzHomePlacement*p,PlzStyle style,const PlzLibraryView*home,const PlzLibrary*library,size_t rows[PLZ_HOME_SLOT_MAX],size_t*count,bool*changed);
/* Commit only after confirming place; pickup/cancel are UI-only until this call.
 * Destination can be an empty slot on a later page. Occupied targets swap. */
PlzResult plz_home_placement_move(PlzHomePlacement*p,PlzStyle style,const PlzLibraryView*home,const PlzLibrary*library,size_t from_slot,size_t to_slot);
/* Confirmed direct Home move: Automatic becomes Manual in the same undoable transaction. */
PlzResult plz_home_placement_move_direct(PlzHomePlacement*,PlzStyle,const PlzLibraryView*,const PlzLibrary*,size_t from_slot,size_t to_slot);
bool plz_home_placement_can_undo(const PlzHomePlacement*p,PlzStyle style);
bool plz_home_placement_undo(PlzHomePlacement*p,PlzStyle style);
PlzResult plz_home_placement_reset(PlzHomePlacement*p,PlzStyle style);
PlzConfigResult plz_home_placement_save(const PlzHomePlacement*p,const char*config_dir);
PlzConfigResult plz_home_placement_load(PlzHomePlacement*p,const char*config_dir);
#endif
