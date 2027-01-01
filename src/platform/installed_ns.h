/* SPDX-License-Identifier: ISC */
#ifndef PLZ_INSTALLED_NS_H
#define PLZ_INSTALLED_NS_H
#include "installed_titles.h"
typedef struct PlzInstalledNs PlzInstalledNs;
PlzInstalledNs *plz_installed_ns_open(PlzInstalledProvider*out);
void plz_installed_ns_close(PlzInstalledNs*ns);
#endif
