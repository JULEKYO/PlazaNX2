/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LAYOUT_CONFIG_H
#define PLZ_LAYOUT_CONFIG_H
#include "menu_view.h"
typedef enum {PLZ_LAYOUT_OK,PLZ_LAYOUT_MISSING,PLZ_LAYOUT_INVALID,PLZ_LAYOUT_IO} PlzLayoutResult;
size_t plz_layout_field_count(void);
const char*plz_layout_field_name(size_t i);
int plz_layout_field_value(const PlzLayoutSpec*s,size_t i);
bool plz_layout_adjust(PlzLayoutSpec*s,size_t i,int direction);
PlzLayoutResult plz_layout_read(const char*file,PlzLayoutSpec*out);
PlzLayoutResult plz_layout_load(const char*dir,PlzLayoutSpec*out);
PlzLayoutResult plz_layout_save(const char*dir,const PlzLayoutSpec*s);
void plz_layout_editor_paint(const PlzLayoutSpec*s,size_t selected,bool invalid,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal);
#endif
