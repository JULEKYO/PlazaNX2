/* SPDX-License-Identifier: ISC */
#ifndef PLZ_INSTALLED_NS_H
#define PLZ_INSTALLED_NS_H
#include "installed_titles.h"
typedef struct PlzInstalledNs PlzInstalledNs;
PlzInstalledNs *plz_installed_ns_open(PlzInstalledProvider*out);
bool plz_installed_ns_icon(PlzInstalledNs*ns,uint64_t id,unsigned char*out,size_t cap,size_t*n);
void plz_installed_ns_close(PlzInstalledNs*ns);
#endif
