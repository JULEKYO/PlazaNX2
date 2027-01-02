/* SPDX-License-Identifier: ISC */
#ifndef PLZ_DIRECT_DRAG_H
#define PLZ_DIRECT_DRAG_H
#include "home_placement.h"
typedef enum {PLZ_DRAG_NO_SOURCE,PLZ_DRAG_CONTROLLER,PLZ_DRAG_TOUCH,PLZ_DRAG_USB,PLZ_DRAG_JOYCON} PlzDirectDragSource;
typedef enum {PLZ_DRAG_IDLE,PLZ_DRAG_PRESSED,PLZ_DRAG_HELD,PLZ_DRAG_CONFIRM} PlzDirectDragStage;
typedef enum {PLZ_DRAG_IGNORE,PLZ_DRAG_CONSUME,PLZ_DRAG_SELECT,PLZ_DRAG_TAP,PLZ_DRAG_PICKUP,PLZ_DRAG_PAGE,PLZ_DRAG_DROP,PLZ_DRAG_CANCEL,PLZ_DRAG_SWIPE} PlzDirectDragActionKind;
#define PLZ_DRAG_HOME_ZONE (SIZE_MAX-1u)
typedef enum {PLZ_DROP_SWAP_OR_MOVE,PLZ_DROP_IN_FOLDER,PLZ_DROP_TO_HOME} PlzDirectDropKind;
typedef struct {uint32_t folder,virtual_id;char path[PLZ_PATH_CAP];} PlzDirectIdentity;
typedef struct {PlzDirectDragSource source;bool pressed,down,released,cancelled;size_t slot;int x,y;int edge;bool page_pressed;uint64_t time_ms;bool position_known;} PlzDirectDragInput;
typedef struct {PlzDirectDragActionKind kind;size_t slot;int page;} PlzDirectDragAction;
/* Pure visual state: never read by gesture acceptance/confirmation. */
typedef struct {bool ready,lift_settled;int x,y,from_x,from_y,target_x,target_y;uint64_t moved_ms,last_ms;} PlzDragMotion;
typedef struct {
 PlzDirectDragStage stage;PlzDirectDragSource source;PlzStyle style;uint64_t start_ms,last_ms,edge_at;int edge,x,y;
 bool moved,can_folder_drop;bool pointer_known;int pointer_x,pointer_y;uint64_t lift_ms;PlzDragMotion motion;uint32_t scope_folder;size_t from,to;PlzDirectIdentity picked,target;
 bool undo_valid,undo_folder,undo_home,undo_after_home;PlzStyle undo_style;uint32_t undo_old_folder,undo_new_folder;size_t undo_from,undo_to;PlzDirectIdentity undo_picked,undo_target;
} PlzDirectDrag;
void plz_direct_drag_init(PlzDirectDrag*);
void plz_direct_drag_cancel(PlzDirectDrag*);
void plz_direct_drag_clear_undo(PlzDirectDrag*);
/* Home or a current visible custom virtual folder, never generated folders. */
bool plz_direct_drag_scope(const PlzLibraryView*,const PlzLibrary*);
bool plz_direct_drag_home_hit(const PlzDirectDrag*,int x,int y);
/* Slot is an addressable display index, including empty slots; SIZE_MAX
 * denotes no hit. Coordinates are normalized logical pixels (1280x720).
 * Controller directions update slot only AFTER pickup. No model mutation. */
PlzDirectDragAction plz_direct_drag_step(PlzDirectDrag*,PlzStyle,const PlzLibraryView*,const PlzLibrary*,const size_t*rows,size_t count,const PlzDirectDragInput*);
PlzResult plz_direct_drag_confirm(PlzDirectDrag*,PlzDirectDropKind,PlzHomePlacement*,PlzStyle,const PlzLibraryView*,PlzLibrary*,const size_t*rows,size_t count);
PlzResult plz_direct_drag_undo(PlzDirectDrag*,PlzHomePlacement*,PlzStyle,const PlzLibraryView*,PlzLibrary*,const size_t*rows,size_t count);
/* Pure presentation geometry. Updates only motion, not the gesture or library. */
bool plz_direct_drag_preview_rect(PlzDirectDrag*,const PlzMenuLayout*,uint64_t now_ms,unsigned duration_ms,bool reduced,PlzRect*,unsigned*lift);
/* Painter overlay; caller renders Home normally underneath. */
void plz_direct_drag_paint(PlzDirectDrag*,const PlzMenuLayout*,const PlzVisualEntry*,size_t,const PlzPaint*,PlzStyle,const PlzCustomColors*,uint64_t now_ms,unsigned duration_ms,bool reduced);
#endif
