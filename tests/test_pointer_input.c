#include "pointer_input.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 int x=0,y=0;assert(!plz_pointer_map(0,0,1280,630,&x,&y));assert(plz_pointer_map(640,315,1280,630,&x,&y)&&x==640&&y==360);
 PlzMenuLayout l;assert(plz_menu_layout(PLZ_WII,20,0,&l));
 PlzPointerClick c={0};PlzPointerEvent e={PLZ_POINTER_USB,true,true,false,false,280,151,0};
 PlzPointerAction a=plz_pointer_action(&c,&l,&e,1280,720,45,100);assert(a.hit&&a.index==0&&!a.activate);
 e.left=true;a=plz_pointer_action(&c,&l,&e,1280,720,45,200);assert(a.hit&&!a.activate);
 e.source=PLZ_POINTER_JOYCON;a=plz_pointer_action(&c,&l,&e,1280,720,45,300);assert(!a.activate); /* different pointer route cannot double click */
 a=plz_pointer_action(&c,&l,&e,1280,720,45,400);assert(a.activate);
 e.source=PLZ_POINTER_TOUCH;a=plz_pointer_action(&c,&l,&e,1280,720,45,420);assert(a.hit&&a.activate&&!c.pending); /* one completed touch tap */
 e.left=false;e.right=true;a=plz_pointer_action(&c,&l,&e,1280,720,45,500);assert(a.context&&!a.activate);
 e.right=false;e.wheel=-1;a=plz_pointer_action(&c,&l,&e,1280,720,45,600);assert(a.page==1&&!a.activate);
 e.wheel=0;e.left=true;e.x=0;a=plz_pointer_action(&c,&l,&e,1280,720,45,700);assert(!a.hit&&!a.activate);
 puts("PASS letterboxed hit mapping, pointer hover, single touch tap, same-source mouse double activation, context and wheel navigation");
}
