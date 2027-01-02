/* SPDX-License-Identifier: ISC
 * Separate hardware test for src/net. Runs only after the user presses A. */
#include <switch.h>
#include "../../src/net/https_client.h"
#include <stdio.h>
#include <string.h>
#define TEMP_FILE "sdmc:/switch/PlazaNX2-network-test.tmp"
/* LICENSE.md at a fixed public commit, so size and digest never change. */
#define FILE_URL "https://github.com/JULEKYO/PlazaNX2/raw/d2d4ebca650cf00de5447cb08f6c107ffdb03084/LICENSE.md"
static const unsigned char file_sha[32] = {
 0x2e,0x71,0xcd,0x94,0x7f,0xbf,0xdf,0x7a,0x8d,0x3f,0x8f,0x38,0x6c,0x1f,0x7b,0x52,
 0xd0,0x6a,0x1d,0xe1,0xde,0xd0,0x3c,0x39,0x14,0x1e,0x65,0x1b,0x9c,0x25,0xd8,0x19};
typedef struct { const char *name, *url; bool file; PlzHttpsError expected; } Test;
static const Test tests[] = {
 {"Secure request to GitHub", "https://api.github.com/repos/JULEKYO/PlazaNX2", false, PLZ_HTTPS_OK},
 {"Redirect, download, SHA-256", FILE_URL, true, PLZ_HTTPS_OK},
 {"Expired certificate refused", "https://expired.badssl.com/", false, PLZ_HTTPS_TLS},
 {"Wrong host name refused", "https://wrong.host.badssl.com/", false, PLZ_HTTPS_TLS},
 {"Untrusted certificate refused", "https://self-signed.badssl.com/", false, PLZ_HTTPS_TLS},
};
#define COUNT (sizeof tests / sizeof *tests)
typedef struct { bool done, pass; PlzHttpsError error; int status; unsigned long long ms; } Outcome;
static Outcome results[COUNT];

static void draw(bool started, size_t current, const PlzHttpsStatus *s, bool stopping) {
 consoleClear();
 printf("Plaza-NX2 network test\n\n");
 if (!started) {
  printf("Contacts github.com and badssl.com over HTTPS. They see your network\naddress, as with any website. No account or personal data is sent.\nOne small temporary file is written to the SD card and removed.\n\nA  Start     +  Exit\n");
  return;
 }
 for (size_t i = 0; i < COUNT; i++) {
  const Outcome *r = &results[i];
  printf("%u. %-32s ", (unsigned)i + 1, tests[i].name);
  if (r->done) printf("%s  (%s, HTTP %d, %llu ms)\n", r->pass ? "PASS" : "FAIL", plz_https_error_text(r->error), r->status, r->ms);
  else if (i == current && s) printf("running, step %d, %llu bytes\n", (int)s->stage, (unsigned long long)s->received);
  else printf("-\n");
 }
 printf("\n%s\n", stopping ? "Stopping..." : current < COUNT ? "+  Stop and exit" : "Finished. Send a photo of this screen.\nA  Run again     +  Exit");
}

static bool begin(PlzHttpsClient *c, size_t i) {
 static const PlzHttpsHeader accept = {"Accept", "application/vnd.github+json"};
 PlzHttpsRequest r = {.url = tests[i].url, .max_response = 256 * 1024, .total_ms = 30000};
 if (tests[i].file) { r.download_path = TEMP_FILE; r.sha256 = file_sha; r.max_redirects = 3; }
 else { r.headers = &accept; r.header_count = 1; }
 return plz_https_start(c, &r);
}

static unsigned long long now(void) { return armTicksToNs(armGetSystemTick()) / 1000000u; }

int main(void) {
 PadState pad;
 consoleInit(NULL);
 padConfigureInput(1, HidNpadStyleSet_NpadStandard);
 padInitializeDefault(&pad);
 PlzHttpsClient *c = plz_https_client_new();
 bool started = false, busy = false, stopping = false;
 size_t at = COUNT;
 unsigned long long since = 0;
 while (c && appletMainLoop()) {
  padUpdate(&pad);
  u64 keys = padGetButtonsDown(&pad);
  if (keys & HidNpadButton_Plus) { if (!busy) break; stopping = true; plz_https_cancel(c); }
  if ((keys & HidNpadButton_A) && at == COUNT) { memset(results, 0, sizeof results); started = true; at = 0; }
  PlzHttpsStatus s = plz_https_poll(c);
  if (busy && s.stage == PLZ_HTTPS_DONE) {
   PlzHttpsResponse r;
   if (plz_https_take(c, &r)) {
    Outcome *o = &results[at];
    *o = (Outcome){true, r.error == tests[at].expected && (r.error || r.status == 200), r.error, r.status, now() - since};
    if (tests[at].file && !r.error && remove(TEMP_FILE)) o->pass = false;
    plz_https_response_clear(&r);
    busy = false;
    at++;
   }
   if (stopping) break;
  } else if (!busy && at < COUNT) {
   since = now();
   busy = begin(c, at);
   if (!busy) { results[at] = (Outcome){true, false, PLZ_HTTPS_SERVICE, 0, 0}; at++; }
  }
  draw(started, at, busy ? &s : NULL, stopping);
  consoleUpdate(NULL);
 }
 plz_https_client_free(c);
 consoleExit(NULL);
 return 0;
}
