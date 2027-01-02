# Build status

| Date | Commit | Host tests | CPU build | GPU build | Real Switch 2 |
|---|---|---|---|---|---|
| 2027-01-02 | `97484f5` | passed in CI (`make test`) | passed in CI | passed in CI | no result recorded here |
| 2027-01-02 | `d2d4ebc` | focused tests passed according to GPT; full suite not completed | skipped | skipped | no result recorded here |
| 2027-01-02 | `020321c` (`ai/app-backend`) | new HTTPS tests passed on Windows with GCC; full suite not run | not built | not built | not tested |

Add a row per tested commit. For hardware tests note firmware, loader version,
steps and result. Compiling is not the same as working on the console.
