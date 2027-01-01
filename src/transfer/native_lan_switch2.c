/* SPDX-License-Identifier: ISC
 * Pinned public libounce socket/NIFM/CSRNG APIs only. No listener opened.
 * Device linking/runtime not tested; host recording test validates ownership. */
#include "native_lan_switch2.h"
#include "plaza_ftp.h"
#include <switch.h>
#include <sys/socket.h> /* SDK socket families + API, not transitive via inet.h */
#include <arpa/inet.h>
#include <string.h>
static void wipe(void*p,size_t n){volatile unsigned char*v=p;while(n--)*v++=0;}
bool plz_native_lan_open(PlzNativeLan*out,bool approved,bool exclusive){if(!out||out->socket_owned||!approved||!exclusive)return false;memset(out,0,sizeof*out);if(R_FAILED(nifmInitialize(NifmServiceType_User)))return false;u32 ip=0,mask=0,gateway=0,dns1=0,dns2=0;Result r=nifmGetCurrentIpConfigInfo(&ip,&mask,&gateway,&dns1,&dns2);nifmExit();if(R_FAILED(r))return false;struct in_addr a={.s_addr=ip},m={.s_addr=mask};if(!inet_ntop(AF_INET,&a,out->ipv4,sizeof out->ipv4)||!inet_ntop(AF_INET,&m,out->netmask,sizeof out->netmask)||!plz_ftp_lan_policy(out->ipv4,out->netmask)){memset(out,0,sizeof*out);return false;}/* Do not call socketExit if initialization fails, including AlreadyInitialized:
 another Plaza network owner may still hold its connection. */if(R_FAILED(socketInitializeDefault())){memset(out,0,sizeof*out);return false;}out->socket_owned=true;return true;}
void plz_native_lan_close(PlzNativeLan*l){if(!l)return;if(l->socket_owned)socketExit();memset(l,0,sizeof*l);}
bool plz_native_lan_entropy(const PlzNativeLan*l,void*out,size_t n){if(!l||!l->socket_owned||!out||!n||n>64)return false;if(R_FAILED(csrngInitialize())){wipe(out,n);return false;}Result r=csrngGetRandomBytes(out,n);csrngExit();if(R_FAILED(r)){wipe(out,n);return false;}return true;}
