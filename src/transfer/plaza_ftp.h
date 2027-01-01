/* SPDX-License-Identifier: ISC */
#ifndef PLAZA_FTP_H
#define PLAZA_FTP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_FTP_PASSWORD_CAP 33u
#define PLZ_FTP_PATH_CAP 512u
typedef struct PlzFtp PlzFtp;
typedef enum {PLZ_FTP_IDLE,PLZ_FTP_AUTHENTICATED,PLZ_FTP_DOWNLOAD,PLZ_FTP_UPLOAD,PLZ_FTP_DONE,PLZ_FTP_FAILED,PLZ_FTP_CANCELLED,PLZ_FTP_STOPPED} PlzFtpState;
typedef struct {
 const char *root;          /* trusted user-selected, actual dedicated transfer directory */
 const char *ipv4,*netmask;  /* explicit local private IPv4 interface and actual netmask */
 uint16_t port;             /* zero requests an OS-selected high port */
 bool allow_plaintext;      /* explicit local approval, FTP auth/data unencrypted */
 bool allow_upload;         /* false default; only existing incoming/ subtree */
 uint64_t max_file_bytes;   /* zero = 16 GiB, maximum 64 GiB */
 uint64_t bytes_per_second; /* optional throttle, zero = unthrottled */
 unsigned lifetime_seconds; /* zero = 15min, max 15min */
} PlzFtpOptions;
typedef struct {PlzFtpState state;uint64_t bytes,total,elapsed_ms,bytes_per_second;unsigned authentication_failures;bool running,upload_enabled;uint16_t port;} PlzFtpProgress;
/* No constructor/listener is invoked automatically. Host POSIX sandbox proof.
 * Explicit plaintext approval AND exact private bind are required. */
PlzFtp *plz_ftp_open(const PlzFtpOptions*);
struct PlzNativeLan;
/* Native build only: requires an exclusively owned initialized LAN session.
 * Native upload is explicitly rejected; exact mounted transfer directory. */
PlzFtp *plz_ftp_open_native(const PlzFtpOptions*,const struct PlzNativeLan*);
/* Credential only for the local settings display; never include in logs. */
bool plz_ftp_password(const PlzFtp*,char out[PLZ_FTP_PASSWORD_CAP]);
PlzFtpProgress plz_ftp_progress(const PlzFtp*);
/* Blocking worker entry, caller owns thread. Stop from UI, join, then close. */
void plz_ftp_run(PlzFtp*);
void plz_ftp_cancel(PlzFtp*);
void plz_ftp_close(PlzFtp*);
/* Pure path policy helper for host tests and eventual native FS adapter. */
/* Pure IPv4 private-unicast/sane subnet policy, no socket or network I/O. */
bool plz_ftp_lan_policy(const char*ipv4,const char*netmask);
bool plz_ftp_ipv4_allowed(uint32_t network_order);
bool plz_ftp_component_allowed(const char*,size_t len);
bool plz_ftp_relative_allowed(const char*);
bool plz_ftp_path(const char*cwd,const char*requested,char out[PLZ_FTP_PATH_CAP]);
#endif
