# Physical game-card identity and availability

The read-only NS adapter uses the pinned official libounce interfaces
`nsIsGameCardInserted`, `nsListApplicationIdOnGameCard`,
`nsCountApplicationContentMeta` and `nsListApplicationContentMetaStatus`.
See [libounce ns.h](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/ns.h)
and [ncm_types.h](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/ncm_types.h).
The service may be unavailable to a homebrew process; that result is **unknown**,
not proof of an empty slot. The adapter does not mount cards, open saves,
read certificates/serials, or change account, entitlement, firmware, or storage.

Card snapshots contain only application IDs. Unknown or invalid lists,
duplicate/zero IDs, oversized responses and observed removal during read
are rejected. Exact IDs identify games even when a card contains multiple
applications. The base Application content meta row may identify GameCard,
BuiltInUser or SdCard storage; patches and add-on content do not determine
base source. Local base storage is **installed storage** rather than proof of
digital purchase or entitlement. If both sources are verified, the normal OS
launch path remains authoritative for eligibility.

Previously verified physical identities survive removal in the separate
CRC-checked `cartridge.v1` file under Plaza's config directory, with FAT
no-overwrite generations/backup recovery. The file contains just application
IDs, no personal data beyond the known game titles. A read-only recovery
session does not write it. Identity history does not itself prove a card is
inserted. Known physical-only titles cannot pass the prelaunch guard when
the card is absent, contains another title, or availability cannot be checked.
An unverified title is not falsely classified physical or digital. The launcher
now keeps the user in its own dialog when neither matching inserted media nor
confirmed installed base storage can be established. Retry or Cancel remains
local; no launch is requested while availability is unknown. Authorization
for verified sources still belongs to the normal operating system.

Polling a small card snapshot and refreshing selected title source requires
no entire SD/library scan. Re-query immediately before a launch request;
a removal after the final check is inherently possible, so actual OS
rejection must still be handled. Retry re-queries current state; cancel
does not request launch. Never force a launch or modify saves.

Host test (actual adapter code with NS API doubles, not hardware):

```sh
cc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -pedantic \
  -Itests/cartridge_ns_stub src/app/cartridge.c src/platform/cartridge_ns.c \
  tests/test_cartridge.c -Wl,--wrap=rename -o /tmp/plz-card-test
/tmp/plz-card-test
```

Tested valid exact single/multi-title lists, empty/different card, invalid
lists, query failures, observed removal, base/patch distinction, pagination,
two saves with FAT no-overwrite rename, restart and backup recovery. The
same test passes ASan/UBSan. Actual NS service availability and live insert/
removal behavior must be tested on the user's Switch 2. No device test
has been performed here.
