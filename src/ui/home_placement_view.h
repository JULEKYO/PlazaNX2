/* SPDX-License-Identifier: ISC */
#ifndef PLZ_HOME_PLACEMENT_VIEW_H
#define PLZ_HOME_PLACEMENT_VIEW_H
#include "home_placement.h"
#include "pointer_input.h"
typedef enum {PLZ_PLACE_CLOSED,PLZ_PLACE_MENU,PLZ_PLACE_EDIT,PLZ_PLACE_CONFIRM,PLZ_PLACE_RESET_CONFIRM} PlzPlacementStage;
typedef enum {PLZ_PLACE_PREVIOUS,PLZ_PLACE_NEXT,PLZ_PLACE_ACCEPT,PLZ_PLACE_BACK} PlzPlacementCommand;
typedef enum {PLZ_PLACE_NONE,PLZ_PLACE_CLOSE,PLZ_PLACE_MODE,PLZ_PLACE_BEGIN_EDIT,PLZ_PLACE_MOVE,PLZ_PLACE_UNDO,PLZ_PLACE_RESET,PLZ_PLACE_SELECT,PLZ_PLACE_PAGE} PlzPlacementActionKind;
typedef struct {PlzPlacementActionKind kind;PlzHomeMode mode;size_t from,to,slot;int page;} PlzPlacementAction;
typedef struct {
 PlzPlacementStage stage;PlzHomeMode mode;bool can_undo,swap;
 unsigned menu_selected;size_t cursor,source,target,source_row,target_row;
 bool pointer_active,pointer_moved,pointer_existing;PlzPointerSource pointer_source;
 int start_x,start_y,edge_direction;uint64_t edge_deadline,edge_seen_ms;
 unsigned pointer_button;const char*open_hint,*back_hint,*page_hint;
} PlzHomePlacementView;
void plz_home_placement_view_open(PlzHomePlacementView*v,PlzHomeMode mode,bool can_undo,size_t selected);
void plz_home_placement_view_begin_edit(PlzHomePlacementView*v,size_t selected);
void plz_home_placement_view_sync(PlzHomePlacementView*v,PlzHomeMode mode,bool can_undo);
void plz_home_placement_view_choose(PlzHomePlacementView*v,size_t slot);
void plz_home_placement_view_hints(PlzHomePlacementView*v,const char*open,const char*back,const char*pages);
/* Outputs model actions only after explicit confirmation. No model mutation. */
PlzPlacementAction plz_home_placement_view_command(PlzHomePlacementView*v,PlzPlacementCommand command,const size_t*rows,size_t count);
/* count is addressable display extent; rows beyond actual placement count
 * must be initialized to SIZE_MAX. Use layout matching current edit page. */
PlzPlacementAction plz_home_placement_view_pointer(PlzHomePlacementView*v,const PlzMenuLayout*layout,const size_t*rows,size_t count,const PlzPointerDragEvent*event,int width,int height,uint64_t now_ms);
/* Menu and confirmations paint full screen/overlay; edit paints on top of the
 * already rendered Home menu. Visual entries indexed by display slot. */
void plz_home_placement_view_paint(const PlzHomePlacementView*v,const PlzMenuLayout*layout,const PlzVisualEntry*entries,size_t count,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
#endif
