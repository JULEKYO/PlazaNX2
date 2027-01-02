# Startup measurements

Open **System Monitor → Startup milestones (this session)** using L/R or the visible page arrows. The same page is available in Diagnostics, and the explicit existing **Export report** action includes the metrics. The session measurements use the existing monotonic application clock; they do not write startup data to disk, start another service or enable hardware sampling.

- **Cached indexed rows at opening:** rows restored before results from discovery are consumed; not necessarily visible or currently validated.
- **First successful present return:** elapsed from application main entry to the first successful rendering/present completion. Not OS boot, actual panel scanout or proof of a physical visible frame.
- **First input cycle completed:** elapsed to completion of the first ordinary dispatch cycle, even if no user input occurred.
- **First indexed Home tile presented:** elapsed to first successful present whose actual painted Home layout contains an indexed entry. An empty library or a user who never opens Home may leave this value unknown.
- **First button dispatched:** elapsed to a nonzero canonical button dispatch, not proof of acceptance and not a requirement for pointer input.
- **First observed Home action:** first input-associated change of Home selection, dock focus, folder/view or modal screen after Home was painted. This is intentionally narrower than "first accepted input"; valid no-op actions and actions outside Home do not supply a measurement.
- **Original quick discovery complete:** elapsed when the main thread observes that the original bounded startup SD discovery has completed and drained its results. Cancelled, replaced, incomplete or capped startup scans do not report success. This is not completion of full SD scanning, installed-title enumeration, artwork loading or metadata validation outside the bounded roots.

Unavailable means the condition has not been observed. UI shows N/A rather than zero. Export keeps microseconds; the page formats timings to milliseconds. No paths, account information or application IDs are added. To compare startup with HBLauncher, perform the same physical workload and measure both under the same conditions; the instrumentation here does not establish a 500ms/1s hardware target.
