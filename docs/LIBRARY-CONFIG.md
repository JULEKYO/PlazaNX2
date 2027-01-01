# Plaza rewrite library configuration, version 1

This codec stores only virtual library organization and discovered-entry metadata; it never opens or changes an NRO, NUP, BreRun file, or game save. The host test caller supplies an existing, trusted Plaza configuration directory. For the Switch target the codec additionally requires the exact sdmc:/switch/Plaza-NX2/config directory. It uses only these fixed file names within that directory: `plz-library.v1`, `plz-library.v1.bak`, `plz-library.v1.tmp`, and `plz-library.v1.bak.tmp`. It is independent of the filesystem scanner.

All integers are unsigned 32-bit little-endian. Strings are length-prefixed raw bytes without a terminating NUL. The file format is:

- Eight-byte ASCII magic `PLZLIB01`.
- Four uint32 values: format version (1), folder count, entry count, next folder ID watermark.
- Each folder: stable ID, color, name length and bytes.
- Each entry: kind (1 NRO, 2 NUP inventory only), folder ID (zero means no folder), flags (bit 0 favorite, bit 1 hidden), path length and bytes, name length and bytes.
- Final CRC32 (IEEE polynomial 0xedb88320, standard initial/final XOR), covering all preceding bytes. No additional bytes permitted.

Bounds match the library model. Folder IDs and case-folded names must be distinct; entry paths are canonical validated SD paths and case-folded unique. All folder references must exist. Unrecognized kinds, flags, version, lengths, duplicate IDs, trailing bytes, bad integrity and embedded NULs are rejected. The CRC protects accidental damage, not malicious tampering. The next-ID watermark preserves the sequence even when the most recently created folder is deleted.

## Save and recovery behavior

Save writes an exclusive temporary file, validates the old primary and preserves it as a rolling backup before renaming the new temporary file over the primary. Only fully written, closed files are renamed; host writes also call fsync before close. On malformed primary plus verified backup, a later save may restore the primary without replacing the backup. A malformed primary with no verified backup refuses a save, to preserve evidence. Temporary paths must not already exist. Interrupted saves may leave an abandoned .tmp: with Plaza closed, inspect the primary and backup, then remove only the known Plaza temporary files before retrying. The codec does not automatically delete files it did not create. Host nonregular files and symlinks are rejected rather than followed.

Load validates into a separate library first, and swaps the existing content only after success. An invalid or missing primary attempts the validated backup and returns `PLZ_CONFIG_BACKUP` (the primary does not change just by loading). A temporarily inaccessible file, capacity mismatch or allocation failure is reported rather than silently downgraded. If both copies are unusable, in-memory state remains unchanged. The caller must display a real recovery status. This is a single-writer API; multi-process concurrent editing is not supported.

Real Linux host tests exercise file I/O, sample roundtrips, backup rotation/recovery, corruption and structural validation with recomputed CRC, preservation of deleted folder IDs, insufficient capacity, existing temporary paths and link protection. Console FAT/SD rename, durability, and startup/recovery UI still need native/hardware tests; nothing here claims a hardware-tested release.
