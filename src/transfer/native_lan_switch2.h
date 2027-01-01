/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NATIVE_LAN_SWITCH2_H
#define PLZ_NATIVE_LAN_SWITCH2_H
#include <stdbool.h>
#include <stddef.h>
typedef struct PlzNativeLan { char ipv4[16],netmask[16];bool socket_owned; } PlzNativeLan;
/* This is an ownership/config adapter, not a native FTP server. Caller must
 * stop conflicting network clients BEFORE explicit approved activation. */
bool plz_native_lan_open(PlzNativeLan*,bool approved,bool exclusive_network_owner);
void plz_native_lan_close(PlzNativeLan*);
/* Native high-entropy secret source. Only usable during owned session. */
bool plz_native_lan_entropy(const PlzNativeLan*,void*,size_t);
#endif
