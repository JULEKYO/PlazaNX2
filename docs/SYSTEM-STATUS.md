# System status and storage

All six themes share a dedicated status band. The actual native adapter uses
the user system clock and local calendar rule, validates the resulting date
and time, and queries the percentage and actual battery charging flag.
The clock/battery refresh is rate-limited to once per second. Values that
cannot be obtained or validated remain explicitly unavailable. No fabricated
battery, charging, clock, FPS or storage values.

Settings → System information shows local time, date, battery, console user
storage and microSD capacity. X explicitly refreshes storage; the normal
menu does not repeatedly mount/query internal content. The adapter queries
the documented NS storage-size service rather than reading or changing
system files; independent init/exit is balanced. All reported free/total
values are validated, displayed as GiB and never used to delete data.

Reviewed official libounce headers: [time](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/time.h),
[PSM](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/psm.h),
[NS](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/ns.h).

The portable formatting, leap-day/range/unknown handling, six-theme nonoverlap
tests and actual native adapter control flow using host-only recording service
doubles pass. The latter asserts opening/refreshing the panel performs the
expected four storage queries and closes cleanly. Physical device service
permissions, returned values, display readability and latency remain untested.
