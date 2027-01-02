# File Manager — private workspace

The standalone File Manager still opens the SD card in read-only browsing mode:
folder navigation, filename search, file/folder filtering, sorting, paging and
metadata only. Opening a file does not run it or inspect its contents.

## Create an empty folder

1. Open File Manager from the ordinary library, search, a pinned tile or toolbar.
2. Select **+ Plaza files** (controller **+**, tap or mouse click). This jumps
   to Plaza's existing app directory, not the system directory.
3. Choose **+ Create workspace**, review the exact name and destination, then
   confirm with **A / +** or the visible Create folder button. B or Cancel
   closes the review without changing the filesystem. If the workspace already
   exists, the shortcut opens it instead.
4. Inside `sdmc:/switch/Plaza-NX2/workspace`, choose **+ New folder**.
   Enter a simple name (letters, digits, spaces, hyphen or underscore);
   **+ Review name** first, then explicitly confirm creation. B cancels at
   either stage.

Only the dedicated Plaza workspace and safe ordinary nested directories can
be created. Existing files or folders are never overwritten, renamed, opened,
moved or deleted; protected names and traversal are rejected. The ordinary
SD browser does not gain general file mutation, and the existing Settings
browser remains unchanged. This is intentionally not an unrestricted file
manager or file-copy tool.

The real native asynchronous browser worker performs the mkdir and refreshes
the selected workspace listing after the explicit confirmation. The Linux
test backend anchors ancestor directories and rejects symlinks. The SD
backend resolves the same scoped path with the existing FAT directory checks;
real-console behavior and physical SD timing are still pending acceptance.

## Verification

- Focused async worker and raster tests: cancelled review and name editing,
  creation and nested creation, collision without changing old bytes,
  rejected protected and traversal names, symlink-replaced parent denied,
  unrelated ordinary and protected file bytes unchanged.
- Full CPU recording renderer and Mesa GLES host fixtures: actual controller,
  touchscreen and mouse routes, root workspace creation, cancellation,
  folder keyboard review, nested folder creation and invalid-name rejection.
  The original read-only search/filter/sort/metadata/root flow remains tested.
- These are host-side tests, not verification on physical Nintendo Switch 2.

## Rename an ordinary workspace folder

Select a folder inside the workspace (not the Workspace root itself), then
press **R stick** or tap/click **Rename folder**. Enter the new name, review
the old name, new name and parent location, and confirm. B/Cancel at either
stage preserves the original folder. A same-name or already-used name cannot
advance to review; a target created after review is still rejected at commit.
The refreshed listing selects the successfully renamed directory.

Only ordinary folders are eligible. The worker validates the source identity
where the platform supplies it, and performs a bounded metadata-only check of
up to 512 entries and eight nested levels: symlinks, protected names, unknown
file types, executable/game/save data or inaccessible contents reject the
entire operation. Only ordinary document/media extensions are accepted.
No individual file is read, written, deleted or overwritten. A successful
rename changes the directory name while preserving all ordinary contents.

Linux uses anchored traversal and the atomic non-replacing rename operation.
Native SD uses the pinned [libounce fsdev folder rename implementation](https://github.com/ouncebrew/libounce/blob/20261127/nx/source/runtime/devices/fs_dev.c)
with a checked absent target; fsdev delegates to the ordinary directory rename
service rather than implementing overwrite/delete. Physical console acceptance
and simultaneous external SD modifications remain unverified.

Focused host tests additionally cover changed/symlink-replaced source, late
collision with unchanged bytes, protected subdirectory, executable file,
invalid names, cancellation and contents preserved after successful rename.
