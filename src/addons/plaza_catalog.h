/* SPDX-License-Identifier: ISC */
#ifndef PLZ_PLAZA_CATALOG_H
#define PLZ_PLAZA_CATALOG_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
/* Curated metadata only. No package URLs, executable bytes or remotely supplied
 * fields. Source repositories are provenance, not installer inputs. */
typedef struct {
 const char *title,*author,*category,*description,*repository,*license,*version;
 bool switch2_documented;
} PlzPlazaEntry;
static const PlzPlazaEntry plz_plaza_catalog[]={
 {"2048","BernardoGiordano","Games","Merge matching number tiles.","BernardoGiordano/2048","MIT","1.1.0",false},
 {"Pixel Painter","16BitWonder","Creative","Draw small pixel-art pictures.","16BitWonder/Pixel-Painter-Switch","MIT","Source listing",false},
 {"Switch Breakout","Justin-Credible","Games","A paddle-and-blocks arcade game.","Justin-Credible/switch-breakout","MIT","Source listing",false},
 {"Space Game NX","vgmoose","Games","An original SDL space shooter.","vgmoose/space-nx","MIT","Source listing",false},
 {"KaiPlayer","mizuiroame","Media","Browse and play local music files.","mizuiroame/kaiplayer","MIT","Source listing",true},
 {"nx.js","TooTallNate","Development","JavaScript runtime for application development.","TooTallNate/nx.js","MIT","Source listing",false},
 {"SuperTux Classic","theheroGAC","Games","Open-source side-scrolling platform game.","theheroGAC/SuperTux-Milestone-2-Multi-Console","GPL-3.0","1.00 (documented port)",false},
 {"OpenTyrian NX","theflippedbit","Games","Open-source scrolling arcade shooter.","theflippedbit/opentyrian-nx","GPL-2.0","Source listing",false},
 {"OpenArena NX","faithvoid","Games","Free standalone arena action game.","faithvoid/OpenArenaNX","GPL-2.0","Source listing",false},
 {"OpenTTD","rsn8887","Simulation","Build and manage transport networks.","rsn8887/OpenTTD","GPL-2.0","1.01 (documented port)",false},
 {"The Powder Toy NX","VelocityRa","Simulation","Interactive particle and physics sandbox.","VelocityRa/powder-nx","GPL-3.0","Source listing",false},
 {"eBookReaderSwitch","SeanOMik","Reading","Read EPUB, PDF and comics offline.","SeanOMik/eBookReaderSwitch","GPL-2.0","Archived project",false},
 {"BookReader","DigitalVlad","Reading","Offline books and comics with touch controls.","DigitalVlad/BookReader-for-Nintendo-Switch","AGPL-3.0+","0.2.0 (documented port)",false},
 {"mGBA","mgba-emu","Emulation","Game Boy Advance emulator; no games included.","mgba-emu/mgba","MPL-2.0","0.11.0",false},
 {"melonDS","melonDS-emu","Emulation","DS emulator; no games included.","melonDS-emu/melonDS-switch","GPL-3.0+","Source listing",false},
 {"pPlay","Cpasjuste","Media","Video playback with subtitles.","Cpasjuste/pplay","GPL-3.0","Switch version unverified",false},
 {"NXMP","proconsule","Media","MPV-based video player.","proconsule/nxmp","GPL-3.0","Release listed",false},
 {"Switchfin","dragonflylee","Media","Client for a user's Jellyfin media server.","dragonflylee/switchfin","Apache-2.0","Release listed",false},
 {"vgedit","vgmoose","Utilities","Touch-friendly text editor.","vgmoose/vgedit","GPL-3.0","Release listed",false},
 {"ConsoleEditor","jiangyibin","Utilities","Simple console text editor.","jiangyibin/ConsoleEditor","GPL-3.0","Source listing",false},
 {"NXGallery","iUltimateLP","Utilities","Transfer the user's own screenshots.","iUltimateLP/NXGallery","MIT","Release listed",false},
 {"ScummVM","ScummVM team","Emulation","Adventure-game interpreter; use lawful game files.","scummvm/scummvm","GPL-3.0","2026.4.0",false},
 {"EasyRPG Player","EasyRPG team","Emulation","Interpreter for RPG Maker 2000 and 2003 games.","EasyRPG/Player","GPL-3.0","0.8.2",false},
 {"NooDS","Hydr8gon","Emulation","DS emulator; no games included.","Hydr8gon/NooDS","GPL-3.0","Builds listed",false},
 {"Calculator NX","EmmmaTech","Utilities","General-purpose calculator.","EmmmaTech/Calculator_NX","MIT","Source listing",false},
 {"Snakey NX","Teddy312","Games","Snake game with solo and local multiplayer.","Teddy312/Snakey-NX","MIT","Source listing",false},
 {"SuDokuL","Mode8fx","Games","Generated Sudoku puzzles at four difficulties.","Mode8fx/SuDokuL","MIT","1.5 (2026-05-10)",false},
 {"Shattered Pixel Dungeon","SwitchGDX / 00-Evan","Games","Open-source roguelike; SwitchGDX source port.","SwitchGDX/shattered-pixel-dungeon-switchgdx","GPL-3.0","Source port",false},
 {"Mindustry","SwitchGDX / Anuken","Simulation","Factory strategy source port; controller support absent.","SwitchGDX/Mindustry-SwitchGDX","GPL-3.0","Source port",false},
 {"Planet Generator","SwitchGDX / zachkasica","Creative","Procedural pixel planets; SwitchGDX source port.","SwitchGDX/Planet-Generator-SwitchGDX","MIT","Source port",false},
 {"Pixel Wheels","SwitchGDX / agateau","Games","Retro overhead racing; SwitchGDX source port.","SwitchGDX/pixelwheels-switchgdx","GPL-3.0+ / Apache-2.0","Source port",false},
 {"MilkyTracker NX","RetroNX / MilkyTracker team","Creative","Editor for composing MOD and XM modules.","retronx-team/MilkyTrackerNX","GPL-3.0 / BSD","Source listing",false},
 {"LOVE Potion","lovebrew","Development","Lua framework for developing original 2D applications.","lovebrew/lovepotion","MIT / zlib","3.0.2 (listed)",false},
};
#define PLZ_PLAZA_COUNT (sizeof plz_plaza_catalog/sizeof *plz_plaza_catalog)
static inline unsigned char plz_plaza_fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+('a'-'A')):c;}
static inline bool plz_plaza_contains(const char*s,const char*q){
 if(!*q)return true;
 for(;*s;s++){const char*a=s,*b=q;while(*a&&*b&&plz_plaza_fold((unsigned char)*a)==plz_plaza_fold((unsigned char)*b)){a++;b++;}if(!*b)return true;}
 return false;
}
static inline bool plz_plaza_matches(const PlzPlazaEntry*e,const char*q,const char*c){
 return (!*c||!strcmp(e->category,c))&&(plz_plaza_contains(e->title,q)||plz_plaza_contains(e->author,q)||plz_plaza_contains(e->description,q)||plz_plaza_contains(e->repository,q));
}
#endif
