/* SPDX-License-Identifier: ISC
 * Original factual summaries of dated public primary-source records.
 * See docs/TIME-CAPSULE.md for evidence and scope. No historical assets.
 */
#include "time_capsule.h"
#include <stdio.h>
#include <string.h>
#define RELEASE(id,date,title,summary,source,platform,url) {id,date,title,summary,url,source,platform,PLZ_HISTORY_RELEASE}
#define COMMIT(id,date,title,summary,url) {id,date,title,summary,url,PLZ_HISTORY_PLAZA,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_SOURCE_COMMIT}
/* Exact public release publication dates (UTC), not inferred from version labels.
 * Chronological order. Same-day entries retain their actual UTC timestamps. */
static const PlzHistoryEntry history[]={
 RELEASE("seedsow-013","2026-10-28T04:56:03Z","Seedsow Lua Editor 0.1.3",
 "A public save-contained Lua editor and optional PC companion were published. The project did not claim broader system access from this release.",
 PLZ_HISTORY_SEEDSOW,PLZ_HISTORY_BOTH,"https://github.com/DialingSpoon527/seedsow-lua-editor/releases/tag/v0.1.3"),
 RELEASE("artemis-v1","2026-11-02T04:02:11Z","Artemis Launcher v1",
 "Alula published a launcher version containing a Seedsow port. This is a dated project release, not evidence that every console firmware was compatible.",
 PLZ_HISTORY_ALULA,PLZ_HISTORY_SWITCH2,"https://github.com/alula/switch-artemis-launcher/releases/tag/v1"),
 RELEASE("artemis-v2","2026-11-05T03:27:22Z","Artemis Launcher v2",
 "The next release addressed save persistence and expanded its documented demo compatibility to Hamidashi Creative.",
 PLZ_HISTORY_ALULA,PLZ_HISTORY_SWITCH2,"https://github.com/alula/switch-artemis-launcher/releases/tag/v2"),
 RELEASE("kaihen-20261114c","2026-11-13T23:58:11Z","kaiHEN 20261114c",
 "An early kaiHEN package included OunceShell, a Switch 2 file manager capable of FTP transfers. Its maintainer still characterized the environment as experimental.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"https://github.com/ouncebrew/kaihen/releases/tag/20261114c"),
 RELEASE("kaihen-20261117-1","2026-11-17T04:29:46Z","kaiHEN developer package",
 "This release made libkaihen available through the devkitPro package ecosystem, alongside the graphics and platform libraries used by native homebrew developers.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"https://github.com/ouncebrew/kaihen/releases/tag/20261117.1"),
 RELEASE("toronja-0937","2026-11-19T10:24:14Z","Toronja 0.9.37",
 "The dual-console 3DS emulator project published a version whose stated changes concentrated on reducing shader compilation pauses on Switch 1.",
 PLZ_HISTORY_TORONJA,PLZ_HISTORY_BOTH,"https://github.com/Olmectron/toronja/releases/tag/v0.9.37"),
 RELEASE("ouncevk-20261123-1","2026-11-24T19:44:27Z","OunceVK shared libraries",
 "The graphics stack gained packaged shared-library options for Vulkan and Zink-based OpenGL / GLES, expanding native porting choices beyond static linking.",
 PLZ_HISTORY_OUNCEVK,PLZ_HISTORY_SWITCH2,"https://github.com/ouncebrew/ouncevk/releases/tag/20261123.1"),
 RELEASE("kaihen-20261128","2026-11-28T16:59:42Z","kaiHEN 20261128",
 "The release documented LayeredFS integration and a versioned shared-library layout. The project continued to warn that its system-level environment was experimental.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"https://github.com/ouncebrew/kaihen/releases/tag/20261128"),
 RELEASE("retroarch-054","2026-12-04T05:42:30Z","RetroArch-S2 0.5.4",
 "A native Switch 2 port release bundled 25 statically linked core executables. Its highlighted correction addressed a PlayStation drive-emulation hang.",
 PLZ_HISTORY_RETROARCH,PLZ_HISTORY_SWITCH2,"https://github.com/NerdsMcGee/retroarch-s2/releases/tag/switch2-v0.5.4"),
 RELEASE("brerun-12","2026-12-20T20:29:54Z","NX2 BreRun 1.2",
 "The project announced experimental support for additional Switch 1 game launches and introduced an in-game performance overlay. Compatibility remained title-dependent.",
 PLZ_HISTORY_BRERUN,PLZ_HISTORY_SWITCH2,"https://github.com/byizmysh/nx2-brerun/releases/tag/v1.2"),
 RELEASE("brerun-13","2026-12-28T21:51:43Z","NX2 BreRun 1.3",
 "The release added ordinary homebrew-menu shortcuts, expanded save-backup management and introduced experimental USB-C file transfer.",
 PLZ_HISTORY_BRERUN,PLZ_HISTORY_SWITCH2,"https://github.com/byizmysh/nx2-brerun/releases/tag/v1.3"),
 RELEASE("ultrahand-270","2026-12-29T10:23:09Z","Ultrahand Overlay 2.7.0",
 "The maintainer published a console-specific Switch 2 overlay package, with higher-resolution presentation and a hold-C entry option. This build required kaiHEN 1.0.0.",
 PLZ_HISTORY_ULTRAHAND,PLZ_HISTORY_BOTH,"https://github.com/ppkantorski/Ultrahand-Overlay/releases/tag/v2.7.0"),
 RELEASE("kaihen-100","2026-12-29T19:32:01Z","kaiHEN 1.0.0",
 "The project released hot-reload functionality for its environment and plugins, crash-reporting improvements, an updated homebrew menu and bundled package management.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"https://github.com/ouncebrew/kaihen/releases/tag/1.0.0"),
 RELEASE("dolphin-126","2026-12-30T04:25:40Z","Dolphin-nx 1.2.6",
 "The dual-console Dolphin port published an upstream update, USB storage support for Switch 2, graphics corrections and safer launcher defaults.",
 PLZ_HISTORY_DOLPHIN,PLZ_HISTORY_BOTH,"https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6"),
 RELEASE("ultrahand-272","2027-01-01T09:16:53Z","Ultrahand Overlay 2.7.2",
 "The release notes identified improvements to overlay continuity between handheld and docked modes and corrections to the Switch 2 glass presentation.",
 PLZ_HISTORY_ULTRAHAND,PLZ_HISTORY_BOTH,"https://github.com/ppkantorski/Ultrahand-Overlay/releases/tag/v2.7.2"),
 COMMIT("plaza-r36","2027-01-01T20:56:10Z","Plaza-NX2 R36 source milestone",
 "Public source history records accessible launcher navigation, application search, folder navigation and asynchronous asset work. This is a code milestone, not a release or console test.",
 "https://github.com/JULEKYO/PlazaNX2/commit/706ab4ec07a7c67464fb220ab5b9c04c1f673ba2"),
 COMMIT("plaza-r40","2027-01-01T22:23:42Z","Plaza-NX2 R40 source milestone",
 "Public source records an optional GLES3 rendering backend and an explicit association with existing BreRun shortcuts. Hardware compatibility is not established by this commit.",
 "https://github.com/JULEKYO/PlazaNX2/commit/234db667cf34909ac0cb302ce9537bd1baeaf110"),
 COMMIT("plaza-r41","2027-01-01T22:43:28Z","Plaza-NX2 R41 source milestone",
 "The repository records improved discovery, toolbar customization, direct Home tile placement and kaiHEN control work. These are implementation changes, separate from console acceptance.",
 "https://github.com/JULEKYO/PlazaNX2/commit/62dc52ccc6c02fa767d5fd36acab137bf99434b5"),
 COMMIT("plaza-r42","2027-01-01T22:55:12Z","Plaza-NX2 R42 source milestone",
 "Public source records local music transport, guarded file actions, folder-to-Home movement and measured profiling work. This entry does not imply a completed V1 release.",
 "https://github.com/JULEKYO/PlazaNX2/commit/429667dbb88f83e8f4e14ef8751910b7ccec4bad")
};
size_t plz_history_count(void){return sizeof history/sizeof *history;}
const PlzHistoryEntry*plz_history_at(size_t n){return n<plz_history_count()?&history[n]:NULL;}
const char*plz_history_source_name(PlzHistorySource s){
    static const char*const names[]={"All sources","Seedsow","Alula","kaiHEN","OunceVK","Toronja","RetroArch-S2","NX2 BreRun","Ultrahand","Dolphin-nx","Plaza-NX2"};
    return (unsigned)s<PLZ_HISTORY_SOURCE_COUNT?names[s]:"Unknown source";
}
const char*plz_history_platform_name(PlzHistoryPlatform p){
    static const char*const names[]={"All platforms","Switch 2 focused","Switch 1 + Switch 2"};
    return (unsigned)p<PLZ_HISTORY_PLATFORM_COUNT?names[p]:"Unknown platform";
}
const char*plz_history_evidence_name(PlzHistoryEvidence e){return e==PLZ_HISTORY_RELEASE?"Upstream release":e==PLZ_HISTORY_SOURCE_COMMIT?"Public source commit":"Unknown evidence";}
static unsigned digit(char c){return (unsigned)(c-'0');}
static unsigned number(const char*p,size_t n){unsigned v=0;for(size_t i=0;i<n;i++)v=v*10+digit(p[i]);return v;}
unsigned plz_history_month(const PlzHistoryEntry*e){return e&&e->utc?number(e->utc,4)*100+number(e->utc+5,2):0;}
size_t plz_history_months(unsigned out[PLZ_HISTORY_MONTH_MAX]){
    size_t n=0;if(!out)return 0;
    for(size_t i=plz_history_count();i-->0;){unsigned month=plz_history_month(&history[i]);if(!n||out[n-1]!=month){if(n==PLZ_HISTORY_MONTH_MAX)break;out[n++]=month;}}
    return n;
}
bool plz_history_month_label(unsigned month,char*out,size_t cap){
    static const char*const names[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    if(!out||!cap)return false;
    int n;if(!month)n=snprintf(out,cap,"All months");else if(month%100>=1&&month%100<=12&&month/100>=2000&&month/100<=2100)n=snprintf(out,cap,"%s %u",names[month%100-1],month/100);else return false;
    return n>=0&&(size_t)n<cap;
}
static bool timestamp(const char*s){
    if(!s||strlen(s)!=20||s[4]!='-'||s[7]!='-'||s[10]!='T'||s[13]!=':'||s[16]!=':'||s[19]!='Z')return false;
    for(size_t i=0;i<19;i++)if(i!=4&&i!=7&&i!=10&&i!=13&&i!=16&&(s[i]<'0'||s[i]>'9'))return false;
    unsigned y=number(s,4),m=number(s+5,2),d=number(s+8,2);
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(y<2025||y>2100||m<1||m>12||!d)return false;
    unsigned max=days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0));
    return d<=max&&number(s+11,2)<24&&number(s+14,2)<60&&number(s+17,2)<60;
}
static bool safe_ascii(const char*s,size_t maximum){if(!s||!*s||strlen(s)>maximum)return false;for(;*s;s++)if((unsigned char)*s<32||(unsigned char)*s>126)return false;return true;}
bool plz_history_validate(void){
    if(!plz_history_count()||plz_history_count()>PLZ_HISTORY_MAX)return false;
    for(size_t i=0;i<plz_history_count();i++){
        const PlzHistoryEntry*e=&history[i];
        if(!safe_ascii(e->id,40)||!timestamp(e->utc)||!safe_ascii(e->title,64)||!safe_ascii(e->summary,240)||
           !safe_ascii(e->url,160)||strncmp(e->url,"https://github.com/",19)||e->source<=PLZ_HISTORY_SOURCE_ALL||e->source>=PLZ_HISTORY_SOURCE_COUNT||
           e->platform<=PLZ_HISTORY_PLATFORM_ALL||e->platform>=PLZ_HISTORY_PLATFORM_COUNT||
           (e->evidence!=PLZ_HISTORY_RELEASE&&e->evidence!=PLZ_HISTORY_SOURCE_COMMIT))return false;
        if(e->evidence==PLZ_HISTORY_RELEASE&&!strstr(e->url,"/releases/tag/"))return false;
        if(e->evidence==PLZ_HISTORY_SOURCE_COMMIT){
            const char*p=strstr(e->url,"/commit/");if(!p||strlen(p+8)!=40||e->source!=PLZ_HISTORY_PLAZA)return false;
            for(p+=8;*p;p++)if(!strchr("0123456789abcdef",*p))return false;
        }
        if(i&&strcmp(history[i-1].utc,e->utc)>=0)return false;
        for(size_t j=0;j<i;j++)if(!strcmp(history[j].id,e->id)||!strcmp(history[j].url,e->url))return false;
    }
    return true;
}
bool plz_history_filter(PlzHistoryFilter f,PlzHistoryResults*out){
    if(!out||(unsigned)f.source>=PLZ_HISTORY_SOURCE_COUNT||(unsigned)f.platform>=PLZ_HISTORY_PLATFORM_COUNT)return false;
    if(f.month){unsigned months[PLZ_HISTORY_MONTH_MAX];size_t n=plz_history_months(months);bool found=false;for(size_t i=0;i<n;i++)if(f.month==months[i])found=true;if(!found)return false;}
    out->count=0;
    size_t n=plz_history_count();for(size_t i=0;i<n;i++){
        size_t j=f.oldest_first?i:n-1-i;const PlzHistoryEntry*e=&history[j];
        if((f.source&&f.source!=e->source)||(f.platform&&f.platform!=e->platform)||(f.month&&plz_history_month(e)!=f.month))continue;
        out->index[out->count++]=j;
    }
    return true;
}
