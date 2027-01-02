/* SPDX-License-Identifier: ISC
 * Original non-operational historical narratives.
 * Evidence and bibliographic provenance: docs/TIME-CAPSULE-EXHIBITS.md and
 * the separately prepared deep-history research document.
 */
#include "museum_articles.h"
#include <stddef.h>
#include <string.h>
typedef struct {const char *id,*article;} Article;
static const Article articles[]={
 {"smilebasic-origins",
 "The desire to write software on a games console predates Switch 2. SmileBoom describes its original Japanese Petit Computer as a 2011 release and marked the series' fifteenth anniversary in March 2026. Its programming product Petit Computer 4 arrived in Japan on 23 May 2019; an international release followed on 23 April 2020.\n\n"
 "These were commercial creative tools. Their users made small games, learned programming and shared their own work before the products attracted security researchers. A programming app is not itself a jailbreak, and its creators have a history independent of the modding scene."},
 {"switch2hacks-founded",
 "Reddit's public metadata dates the creation of r/switch2hacks to 26 December 2024 UTC. Before Nintendo had fully revealed its successor, enthusiasts had already created a place to discuss a future research scene.\n\n"
 "A gathering place is not a working demonstration. The early story is not one of immediate technical victory, but of people willing to watch a new platform, wait for reliable evidence and compare findings when they appeared."},
 {"prelaunch-discussion",
 "A new console was still a question mark in January 2025. Public commentary asked whether independent software would ever become possible on the successor, and warned against treating expectations as proof.\n\n"
 "This is a museum of evidence rather than predictions. Contemporary discussion is valuable for reconstructing what observers hoped for and what they did not know; it cannot establish that a jailbreak or homebrew application already worked."},
 {"switch2-reveal",
 "Before the public reveal, enthusiasts were discussing a machine whose actual behaviour they could not test. On 2 April 2025 Nintendo presented its new console and announced a 5 June launch.\n\n"
 "The announcement gave researchers and hobbyists a real public platform to observe. It did not establish any independent software capabilities. For a historian, the commercial reveal marks the beginning of a new chapter rather than the date of a technical discovery."},
 {"civilization-vii-release",
 "Civilization VII arrived on Nintendo Switch on 11 February 2025. Its enhanced Switch 2 edition launched on 5 June, alongside the successor console. Publisher materials presented it as an ambitious turn-based strategy game.\n\n"
 "The commercial release and its later relevance to homebrew history are separate events. The appearance of a named community research project in November 2026 gave this familiar title another place in the archive, but the launch date itself was not a security discovery."},
 {"seedsow-release",
 "Seedsow Lullaby is an Aniplex visual novel about family and a fantasy journey. Its Switch publication on 30 April 2025 preceded the release of Switch 2. It was never sold as a homebrew mechanism.\n\n"
 "Its name later became part of the research scene's history. A museum must separate that subsequent history from the work's original creative and commercial context. Treating a game's release as the date of a technical discovery would distort both."},
 {"console-launch",
 "Nintendo released Switch 2 on 5 June 2025. A new generation of players, developers and researchers now had real hardware, rather than only public announcements, to learn about. The launch titles belonged to a normal commercial ecosystem.\n\n"
 "Some early hobbyists and researchers experimented with the platform, but broad native homebrew was not established by launch itself. The distinction between a sold product and independently demonstrated research remains central to this history."},
 {"first-graphics-demo",
 "On launch day, David Buchanan shared a modest graphical demonstration on Switch 2. The public author post framed the result cautiously; a small visual experiment was not proof of unrestricted native homebrew.\n\n"
 "Its historical value lies in the transition from speculation to visible experimentation. The limited scope is just as important as the milestone itself. A public video can show what someone reports having achieved without necessarily proving every broader claim about the machine."},
 {"community-growth",
 "On 18 June 2025, thirteen days after launch, the r/switch2hacks moderation team reported ten thousand members. They announced a new Discord with nearly five hundred members and policies intended to address misinformation.\n\n"
 "These figures were the moderators' reported counts, not an independent census. They show how quickly the social side of the scene was growing, without implying that the community had already produced a complete jailbreak. Comparing public claims and evidence was becoming an important community task."},
 {"early-record-gap",
 "Small games and graphical demos matter in homebrew history because they are a visible demonstration of independent creation. PICO-8 is a software-defined fantasy console with a deliberately compact creative format. It should not be confused with unrelated hardware or with a port of a single game labelled as a complete emulator.\n\n"
 "A later publicly documented Switch 2 adaptation of Celeste Classic identifies itself as experimental, with limited physical testing and no sound. The archive has not established the first PICO-8 emulator demonstration on Switch 2, its project identity or exact date. The record also does not verify a continuous series of early datamining milestones. This is an archival gap, not evidence that such experiments never occurred."},
 {"ns2jb-milestone",
 "In October 2026 Sammy Hajhamid, also known as pepsipu, publicly documented NS2JB and presented a demonstration involving modified Mario Kart World content. The research was a milestone between isolated early experiments and broader interest in tools and independent applications.\n\n"
 "The access described was temporary, not unrestricted or permanent control of every console or firmware. Publication metadata differs: the author's index gives 21 October, the public announcement 22 October, and an internal dateline 18 October. The museum uses a public milestone range, not a fictional precise time. No research reproduction method is included."},
 {"smilebasic-services",
 "SmileBASIC 4 had been identified in contemporaneous research disclosures. During October and November 2026, its publisher also issued notices for its established creative community. SmileBoom announced service maintenance on 21 October, partial restoration on 22 October, further restoration on 26 October and another restoration notice on 18 November.\n\n"
 "The notices document service status rather than technical console changes. Their timing alone cannot establish that the Switch 2 research caused the maintenance, or that every feature returned at once. The existing community of creators deserves its own place in the historical record."},
 {"civswitch-milestone",
 "The community project CivSwitch appeared in November 2026; Gezine's initial public release is dated 1 November. This is the documented point where Civilization VII became a distinct chapter of the early scene.\n\n"
 "The named research release demonstrates that contributors were investigating several avenues rather than relying on one early result. It does not show unrestricted system access or a universal homebrew solution. The archive records the project and release day without identifying a usable configuration, reproducing research, explaining implementation or distributing material."},
 {"firmware-update",
 "Nintendo's US update history dates a major system release to 9 November 2026, while the UK record gives 10 November. Reports of setbacks accompanied the rapidly changing landscape. The date itself does not establish exactly how every earlier demonstration was affected.\n\n"
 "Research results and software compatibility are different kinds of evidence. A public milestone can remain historically significant even when later updates or dependencies change the practical state of the platform."},
 {"community-demo",
 "A published application port test log on 14 November 2026 describes a visible display demonstration on Switch 2 hardware. Such evidence is more concrete than an untested build or an optimistic prediction.\n\n"
 "But a specific author's hardware report is not evidence that other applications or every console configuration work. Maintaining independent software required testing, documentation and repeated engineering work far beyond a single demonstration."},
 {"seedsow-compatibility",
 "A dated community release note on 17 November 2026 documents Seedsow compatibility work. By this point the visual novel had become part of the practical history of the scene. The release note does not establish the date of an earlier discovery.\n\n"
 "Compatibility had become a recurring engineering concern. The difference between a one-time result and a repeatable, maintainable tool is one of the most important themes of this period."},
 {"shared-tooling",
 "A dated community release record on 27 November 2026 describes reusable development libraries. This is a different kind of milestone from the initial research demonstrations: developers could share common building blocks instead of reinventing every part of each project.\n\n"
 "The ecosystem's maturation depended on continued work by many contributors, testing and version compatibility. A named public release is evidence of development progress, not an assertion that every possible application has been verified."}
};
const char *plz_museum_article(const char *exhibit_id){
 if(!exhibit_id)return NULL;
 for(size_t i=0;i<sizeof articles/sizeof *articles;i++)
  if(!strcmp(exhibit_id,articles[i].id))return articles[i].article;
 return NULL;
}
