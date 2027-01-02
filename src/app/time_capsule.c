/* SPDX-License-Identifier: ISC
 * Original factual summaries of dated public primary-source records.
 * See docs/TIME-CAPSULE.md for evidence and scope. No historical assets.
 */
#include "time_capsule.h"
#include <stdio.h>
#include <string.h>
#define RELEASE(id,date,title,summary,source,platform,url) {id,date,title,summary,url,source,platform,PLZ_HISTORY_RELEASE}
#define RECORD(id,date,title,summary,source,platform,evidence,citation) {id,date,title,summary,citation,source,platform,evidence}
#define COMMIT(id,date,title,summary,url) {id,date,title,summary,url,PLZ_HISTORY_PLAZA,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_SOURCE_COMMIT}
/* Exact public release publication dates (UTC), not inferred from version labels.
 * Chronological order. Same-day entries retain their actual UTC timestamps. */
static const PlzHistoryEntry history[]={
 RECORD("smilebasic-origins","2019-05-23","SmileBASIC before Switch 2",
 "SmileBoom released its Japanese console programming tool on 23 May 2019; an international version followed on 23 April 2020. These commercial creative tools predated their later relevance to research.",
 PLZ_HISTORY_SMILEBOOM,PLZ_HISTORY_SWITCH1_CONTEXT,PLZ_HISTORY_PUBLICATION,"SmileBoom, Petit Computer 4 anniversary news, 23 May 2026; international release announcement, 23 Apr 2020"),
 RECORD("switch2hacks-founded","2024-12-26","A gathering place before launch",
 "Reddit records the creation of r/switch2hacks before Nintendo revealed its successor. A community dedicated to future research already existed; working homebrew or a jailbreak was not established by its creation.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_PUBLICATION,"Reddit public community metadata, created_utc 1735239359; https://www.reddit.com/r/switch2hacks/about.json"),
 RECORD("prelaunch-discussion","2025-01-24","Before launch: the unanswered questions",
 "Community discussion considered what a successor might mean for console research. It was speculation, not proof of working homebrew or a confirmed jailbreak.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_COMMUNITY_REPORT,"ihaveahax, public blog archive, 24 Jan 2025; blog.ihaveahax.net/2025/01/"),
 RECORD("switch2-reveal","2025-04-02","A console revealed",
 "Nintendo presented the Switch 2 in a dedicated Direct. The public announcement established the hardware as a distinct platform; independent software support remained an open question.",
 PLZ_HISTORY_NINTENDO,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_ANNOUNCEMENT,"Nintendo Direct: Nintendo Switch 2, 2 Apr 2025"),
 RECORD("seedsow-release","2025-04-30","Seedsow Lullaby published",
 "Aniplex published the game before the new console arrived. It later became part of community history; the original commercial publication was not a homebrew breakthrough.",
 PLZ_HISTORY_ANIPLEX,PLZ_HISTORY_BOTH,PLZ_HISTORY_PUBLICATION,"Nintendo official game listing: Seedsow Lullaby, release 30 Apr 2025"),
 RECORD("console-launch","2025-06-05","Launch day",
 "Nintendo released Switch 2. Researchers and hobbyists began to learn about a new platform, but broad native homebrew was not established by launch itself.",
 PLZ_HISTORY_NINTENDO,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_ANNOUNCEMENT,"Nintendo official Switch 2 launch information, 5 Jun 2025"),
 RECORD("civilization-vii-release","2025-06-05","Civilization VII on Switch 2",
 "After the original Switch edition appeared on 11 February 2025, the enhanced Switch 2 edition launched on 5 June. This commercial game release was not a research discovery.",
 PLZ_HISTORY_2K,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_PUBLICATION,"Nintendo official Civilization VII - Switch 2 Edition listing, 5 Jun 2025; Take-Two launch record, 11 Feb 2025"),
 RECORD("first-graphics-demo","2025-06-05","A limited public graphics demonstration",
 "David Buchanan publicly demonstrated a limited visual result on launch day. A narrow demonstration is important historical evidence, not proof of a complete or persistent homebrew environment.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_ANNOUNCEMENT,"David Buchanan, public demonstration announcement, 5 Jun 2025"),
 RECORD("community-growth","2025-06-18","Ten thousand members",
 "A moderator announcement reported 10,000 subreddit members and a new Discord with nearly 500 members. The growing community also introduced rules tackling misinformation. That growth did not prove a working jailbreak.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_ANNOUNCEMENT,"r/switch2hacks, 10,000 MEMBERS!!! & subreddit updates!, 18 Jun 2025"),
 RECORD("early-record-gap","2025-06-19/2026-10-20","The missing chapters",
 "Early PICO-8-related demonstrations remain an archival gap: a first date, precise project identity and independent evidence have not been established. The archive does not present unverified claims as discoveries.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_ARCHIVE_GAP,"Curatorial note: chronology between documented milestones, not an event date"),
 RECORD("ns2jb-milestone","2026-10-21/2026-10-22","NS2JB enters the public record",
 "Sammy Hajhamid publicly documented NS2JB research. Available records differ by one day; the work is a milestone, not proof of persistent access or every firmware working. No procedures are preserved here.",
 PLZ_HISTORY_NS2JB,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_PUBLICATION,"Sammy Hajhamid, jailbreaking the switch 2; author index Oct 21, public announcement Oct 22, internal dateline Oct 18 (conflicting)"),

 RECORD("smilebasic-services","2026-10-21/2026-11-18","SmileBASIC service notices",
 "SmileBoom issued service notices on 21, 22 and 26 October and 18 November 2026. They document maintenance and restoration notices, not evidence that console research caused service disruptions.",
 PLZ_HISTORY_SMILEBOOM,PLZ_HISTORY_SWITCH1_CONTEXT,PLZ_HISTORY_ANNOUNCEMENT,"SmileBoom official news archive, notices 21, 22, 26 Oct and 18 Nov 2026; https://petc4.smilebasic.com/news?lang=en"),
 RELEASE("seedsow-013","2026-10-28T04:56:03Z","Seedsow Lua Editor 0.1.3",
 "A public software editor was published. It represented a narrower form of experimentation than a complete native homebrew ecosystem.",
 PLZ_HISTORY_SEEDSOW,PLZ_HISTORY_BOTH,"Seedsow Lua Editor v0.1.3, publication record, 28 Oct 2026"),
 RECORD("civswitch-milestone","2026-11-01","CivSwitch in the public record",
 "Gezine published a named community research project associated with Civilization VII. The release marks another chapter of the early scene but does not establish a universal jailbreak. No reproduction method is preserved.",
 PLZ_HISTORY_GEZINE,PLZ_HISTORY_BOTH,PLZ_HISTORY_RELEASE,"Gezine, CivSwitch, initial public release metadata, 1 Nov 2026"),
 RELEASE("artemis-v1","2026-11-02T04:02:11Z","Artemis Launcher v1",
 "Alula published a launcher version containing a Seedsow port. This is a dated project release, not evidence that every console firmware was compatible.",
 PLZ_HISTORY_ALULA,PLZ_HISTORY_SWITCH2,"Artemis Launcher v1, public release record, 2 Nov 2026"),
 RELEASE("artemis-v2","2026-11-05T03:27:22Z","Artemis Launcher v2",
 "The next release addressed persistence and broadened documented compatibility. This illustrates the practical work required after early experiments.",
 PLZ_HISTORY_ALULA,PLZ_HISTORY_SWITCH2,"Artemis Launcher v2, public release record, 5 Nov 2026"),
 RECORD("firmware-update","2026-11-09/2026-11-10","Firmware changes and setbacks",
 "System updates arrived with differing regional publication dates. The changing environment meant research results and compatible tools could not be presumed universal.",
 PLZ_HISTORY_NINTENDO,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_ANNOUNCEMENT,"Nintendo official system update history, 9-10 Nov 2026"),
 RELEASE("kaihen-20261114c","2026-11-13T23:58:11Z","kaiHEN 20261114c",
 "An early project package documented a file-management application. Its maintainer still characterized the environment as experimental.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"kaiHEN 20261114c, upstream release notes"),
 RECORD("community-demo","2026-11-14","Visible progress: an application demo",
 "A community graphics application demonstration made progress visible. Such documented demos moved discussion beyond speculation, but did not establish support across all consoles.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_COMMUNITY_REPORT,"fastcars-recomp-nx2, public port plan hardware-test log, 14 Nov 2026"),
 RECORD("seedsow-compatibility","2026-11-17","Compatibility becomes a priority",
 "A dated community release note recorded Seedsow compatibility work. Limited demonstrations were evolving toward repeatable tools, with platform support still dependent on version.",
 PLZ_HISTORY_SEEDSOW,PLZ_HISTORY_BOTH,PLZ_HISTORY_RELEASE,"kaiHEN 20261117 compatibility release notes, 17 Nov 2026"),
 RELEASE("kaihen-20261117-1","2026-11-17T04:29:46Z","kaiHEN developer package",
 "This release made libkaihen available through the devkitPro package ecosystem, alongside the graphics and platform libraries used by native homebrew developers.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"kaiHEN 20261117.1, upstream release notes"),
 RELEASE("toronja-0937","2026-11-19T10:24:14Z","Toronja 0.9.37",
 "The dual-console 3DS emulator project published a version whose stated changes concentrated on reducing shader compilation pauses on Switch 1.",
 PLZ_HISTORY_TORONJA,PLZ_HISTORY_BOTH,"https://github.com/Olmectron/toronja/releases/tag/v0.9.37"),
 RELEASE("ouncevk-20261123-1","2026-11-24T19:44:27Z","OunceVK shared libraries",
 "The graphics stack gained packaged shared-library options for Vulkan and Zink-based OpenGL / GLES, expanding native porting choices beyond static linking.",
 PLZ_HISTORY_OUNCEVK,PLZ_HISTORY_SWITCH2,"https://github.com/ouncebrew/ouncevk/releases/tag/20261123.1"),
 RECORD("shared-tooling","2026-11-27","From individual work to shared tooling",
 "A dated public library note recorded shared development tooling. Reusable building blocks helped independent authors turn demonstrations into a broader software ecosystem.",
 PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_PUBLICATION,"kaiHEN 20261127.1 shared infrastructure release record, 27 Nov 2026"),
 RELEASE("kaihen-20261128","2026-11-28T16:59:42Z","kaiHEN 20261128",
 "The release documented improvements to shared development libraries and integration. The project continued to warn that its environment was experimental.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"kaiHEN 20261128, upstream release notes"),
 RELEASE("retroarch-054","2026-12-04T05:42:30Z","RetroArch-S2 0.5.4",
 "An emulator frontend port release showed an expanding application ecosystem. Its release notes reported a PlayStation compatibility correction.",
 PLZ_HISTORY_RETROARCH,PLZ_HISTORY_SWITCH2,"https://github.com/NerdsMcGee/retroarch-s2/releases/tag/switch2-v0.5.4"),
 RELEASE("brerun-12","2026-12-20T20:29:54Z","NX2 BreRun 1.2",
 "The project announced experimental support for additional Switch 1 game launches and introduced an in-game performance overlay. Compatibility remained title-dependent.",
 PLZ_HISTORY_BRERUN,PLZ_HISTORY_SWITCH2,"NX2 BreRun 1.2 public release notes, 20 Dec 2026"),
 RELEASE("brerun-13","2026-12-28T21:51:43Z","NX2 BreRun 1.3",
 "The release added ordinary homebrew-menu shortcuts, expanded save-backup management and introduced experimental USB-C file transfer.",
 PLZ_HISTORY_BRERUN,PLZ_HISTORY_SWITCH2,"NX2 BreRun 1.3 public release notes, 28 Dec 2026"),
 RELEASE("ultrahand-270","2026-12-29T10:23:09Z","Ultrahand Overlay 2.7.0",
 "The maintainer published an overlay package with higher-resolution presentation for Switch 2. This illustrated growing interest in polished interfaces.",
 PLZ_HISTORY_ULTRAHAND,PLZ_HISTORY_BOTH,"Ultrahand Overlay 2.7.0 public release notes, 29 Dec 2026"),
 RELEASE("kaihen-100","2026-12-29T19:32:01Z","kaiHEN 1.0.0",
 "The project published a milestone with stability and developer-experience improvements. It reflected the growing role of shared application infrastructure.",
 PLZ_HISTORY_KAIHEN,PLZ_HISTORY_SWITCH2,"kaiHEN 1.0.0, upstream release notes"),
 RELEASE("dolphin-126","2026-12-30T04:25:40Z","Dolphin-nx 1.2.6",
 "The dual-console Dolphin port published an upstream update, USB storage support for Switch 2, graphics corrections and safer launcher defaults.",
 PLZ_HISTORY_DOLPHIN,PLZ_HISTORY_BOTH,"https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6"),
 RELEASE("ultrahand-272","2027-01-01T09:16:53Z","Ultrahand Overlay 2.7.2",
 "The release notes identified improvements to overlay continuity between handheld and docked modes and corrections to the Switch 2 glass presentation.",
 PLZ_HISTORY_ULTRAHAND,PLZ_HISTORY_BOTH,"https://github.com/ppkantorski/Ultrahand-Overlay/releases/tag/v2.7.2"),
 COMMIT("plaza-r42","2027-01-01T22:55:12Z","Plaza-NX2 R42 source milestone",
 "Public source records local music transport, guarded file actions, folder-to-Home movement and measured profiling work. This entry does not imply a completed V1 release.",
 "https://github.com/JULEKYO/PlazaNX2/commit/429667dbb88f83e8f4e14ef8751910b7ccec4bad")
};
size_t plz_history_count(void){return sizeof history/sizeof *history;}
const PlzHistoryEntry*plz_history_at(size_t n){return n<plz_history_count()?&history[n]:NULL;}
const char*plz_history_source_name(PlzHistorySource s){
    static const char*const names[]={"All sources","Seedsow","Alula","kaiHEN","OunceVK","Toronja","RetroArch-S2","NX2 BreRun","Ultrahand","Dolphin-nx","Plaza-NX2","Nintendo","Community","NS2JB","Aniplex","SmileBoom","2K","Gezine"};
    return (unsigned)s<PLZ_HISTORY_SOURCE_COUNT?names[s]:"Unknown source";
}
const char*plz_history_platform_name(PlzHistoryPlatform p){
    static const char*const names[]={"All platforms","Switch 2 focused","Switch 1 + Switch 2","Switch 1 context"};
    return (unsigned)p<PLZ_HISTORY_PLATFORM_COUNT?names[p]:"Unknown platform";
}
const char*plz_history_evidence_name(PlzHistoryEvidence e){switch(e){case PLZ_HISTORY_RELEASE:return "Release record";case PLZ_HISTORY_SOURCE_COMMIT:return "Public source commit";case PLZ_HISTORY_ANNOUNCEMENT:return "Public announcement";case PLZ_HISTORY_PUBLICATION:return "Primary publication";case PLZ_HISTORY_COMMUNITY_REPORT:return "Community report";case PLZ_HISTORY_ARCHIVE_GAP:return "Archival gap";default:return "Unknown evidence";}}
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
    if(y<2019||y>2100||m<1||m>12||!d)return false;
    unsigned max=days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0));
    return d<=max&&number(s+11,2)<24&&number(s+14,2)<60&&number(s+17,2)<60;
}
static bool date_record(const char*s){
    size_t n=s?strlen(s):0;
    if(n==20)return timestamp(s);
    if(n!=10&&n!=21)return false;
    char lower[21],upper[21];
    snprintf(lower,sizeof lower,"%.10sT00:00:00Z",s);
    if(!timestamp(lower))return false;
    if(n==10)return true;
    if(s[10]!='/')return false;
    snprintf(upper,sizeof upper,"%.10sT00:00:00Z",s+11);
    return timestamp(upper)&&strcmp(lower,upper)<=0;
}
static bool safe_ascii(const char*s,size_t maximum){if(!s||!*s||strlen(s)>maximum)return false;for(;*s;s++)if((unsigned char)*s<32||(unsigned char)*s>126)return false;return true;}
bool plz_history_validate(void){
    if(!plz_history_count()||plz_history_count()>PLZ_HISTORY_MAX)return false;
    for(size_t i=0;i<plz_history_count();i++){
        const PlzHistoryEntry*e=&history[i];
        if(!safe_ascii(e->id,40)||!date_record(e->utc)||!safe_ascii(e->title,64)||!safe_ascii(e->summary,240)||
           !safe_ascii(e->url,160)||e->source<=PLZ_HISTORY_SOURCE_ALL||e->source>=PLZ_HISTORY_SOURCE_COUNT||
           e->platform<=PLZ_HISTORY_PLATFORM_ALL||e->platform>=PLZ_HISTORY_PLATFORM_COUNT||
           (e->evidence<PLZ_HISTORY_RELEASE||e->evidence>PLZ_HISTORY_ARCHIVE_GAP))return false;
        if(e->evidence==PLZ_HISTORY_SOURCE_COMMIT){
            const char*p=strstr(e->url,"/commit/");if(!p||strlen(p+8)!=40||e->source!=PLZ_HISTORY_PLAZA)return false;
            for(p+=8;*p;p++)if(!strchr("0123456789abcdef",*p))return false;
        }
        if(i&&strcmp(history[i-1].utc,e->utc)>0)return false;
        for(size_t j=0;j<i;j++)if(!strcmp(history[j].id,e->id))return false;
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
