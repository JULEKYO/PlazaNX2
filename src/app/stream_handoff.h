/* SPDX-License-Identifier: ISC */
#ifndef PLZ_STREAM_HANDOFF_H
#define PLZ_STREAM_HANDOFF_H
#include "nro_metadata.h"
/* Recognition, not authenticity or runtime compatibility. Source identity is
 * self-described NACP; SHA-256 binds explicit confirmation to exact bytes. */
typedef enum {PLZ_STREAM_INVALID,PLZ_STREAM_MISSING,PLZ_STREAM_UNMATCHED,
 PLZ_STREAM_CANDIDATE,PLZ_STREAM_CHANGED,PLZ_STREAM_DECLINED,PLZ_STREAM_READY} PlzStreamState;
typedef struct {char path[512];PlzNroMetadata metadata;uint64_t bytes;unsigned char digest[32];} PlzStreamCandidate;
typedef struct {uint64_t device,inode,bytes;int64_t modified,changed;} PlzStreamStamp;
typedef struct {char path[512],argv[2048];PlzStreamStamp stamp;} PlzStreamHandoff;
typedef bool(*PlzStreamContinue)(void*);
size_t plz_stream_path_count(void);
const char *plz_stream_path(size_t index);
const char *plz_stream_releases_url(void);
/* Run on worker. Checks known upstream installation paths only.
 * Never downloads, reads credentials/host configuration, or calls loader. */
PlzStreamState plz_stream_probe_cancellable(const char *sd_root,size_t path_index,PlzStreamCandidate *out,PlzStreamContinue keep_going,void *context);
PlzStreamState plz_stream_probe(const char *sd_root,size_t path_index,PlzStreamCandidate *out);
/* Requires explicit confirmation of the source and user-selected candidate.
 * Re-probes and hashes immediately before returning ordinary NRO path/argv.
 * READY is only a descriptor: caller must still use ordinary launch path. */
PlzStreamState plz_stream_prepare_cancellable(const char *sd_root,const PlzStreamCandidate *selected,bool confirmed,PlzStreamHandoff *out,PlzStreamContinue keep_going,void *context);
/* Fast stamp/path/header recheck immediately before the existing loader. Not
   atomic protection from a concurrent malicious writer, no NRO handle ABI. */
bool plz_stream_handoff_fresh(const char *sd_root,const PlzStreamHandoff *);
PlzStreamState plz_stream_prepare(const char *sd_root,const PlzStreamCandidate *selected,bool confirmed,PlzStreamHandoff *out);
#endif
