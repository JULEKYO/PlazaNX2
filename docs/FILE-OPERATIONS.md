# Optional user-file operations

The SD browser opens in read-only mode. Y opens a guarded action menu for the
selected file; Plus opens Plaza's reversible trash. Copy, Move, Rename, Trash
and Restore always show an exact source/destination and the byte count before
confirmation. Copy and restore verify SHA-256, staging occurs on the same
filesystem and existing destinations are never overwritten. Cancel safely
stops a pending copy; source files are not deleted by cancellation.

Only ordinary allowlisted user documents/media in supported top-level user
directories are eligible. The tool rejects system, save, backend, game and
executable files, hidden paths, symlinks, and unsupported file types. Directory
moves, bulk operations, permanent purge and executable launch are not available
through this tool. Trash is local to Plaza, with the original relative path,
size and digest in a validated manifest. Restore refuses an occupied source
path or corrupt content. No account or network is accessed.

An independent worker handles I/O, hashing, progress and cancellation. The
read-only browser remains the default. Tested against synthetic host files and
a simulated FAT no-overwrite rename adapter: actual byte copies, late
collisions, cancel, rename, move, trash and restore across restarts, invalid
paths and symlinks, and controller/touch confirmation UI. Real SD behavior and
hardware timings must be accepted on Switch 2 before production use.
