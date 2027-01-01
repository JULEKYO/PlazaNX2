/* SPDX-License-Identifier: ISC */
/* Build-only symbol/link diagnostic. Running it still performs no networking. */
#include "native_release.h"
int main(void){PlzNativeRelease*t=plz_native_release_start(false,false);if(t){plz_native_release_free(t);return 1;}return 0;}
