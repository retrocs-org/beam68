# Focused native checks

Build and run sequentially with Amiga Workbench closed:

```sh
BEAM68_CC=/path/to/m68k-amigaos-gcc python3 scripts/run-native-qa.py \
  --suite features --output outputs/testing/features-next
BEAM68_CC=/path/to/m68k-amigaos-gcc python3 scripts/run-native-qa.py \
  --suite lowend --output outputs/testing/lowend-next
```

The wrapper uses `/Applications/Amiga Workbench.app`, creates private inputs and
a disposable Workbench copy, retains compact logs/runtime and QA hashes/JUnit and
removes the copied OS and input profile. It does not stage QA into persistent
Builds. Use a new output path. NAT is the default; transport fixtures are local.
`--skip-build` is appropriate only for already rebuilt matching QA binaries.

The `wikipedia` suite checks loading, cancellation, Retry, translated summary windows,
Copy actions and allocation-failure recovery. See [browser handoff](BROWSER_HANDOFF.md)
for optional real-browser and bookmark checks.

The feature suite exercises result actions and details, named-search save/load,
Preferences search and drawer rules, three small-screen layouts, plugin settings,
Aminet resume choices and real native HTTP loopback fixtures. Notifications are
sent directly to test windows; physical input delivery is outside its scope.

The low-end profile selects 68020, no expansion memory and 640x256. The launcher's
base memory remains; the log records actual total/free bytes. It measures 25
synthetic queries over 2,000 items, cache restore, then typed-prefix search/render
during incremental scanning of 512 fixture files. Released limits are unchanged.
These repeatable guest timings are not physical hardware or keystroke timings;
record slow cases as well as passes. Use a real low-end Amiga for hardware claims.

See [Installer automation](INSTALLER_AUTOMATION.md) for actual packaged lifecycle
and extended destination checks. No check publishes or updates release assets.

Additional development coverage includes sliced matching equivalence and query
replacement, saved-search edit Apply/Cancel/duplicates, local text preview,
retained Aminet slot inspection, verification cancellation and guarded discard.
The low-end log also records individual matching slices separately from total
query completion, alongside the existing synchronous baseline. Slice budgets
are cooperative and cannot bound a stalled filesystem operation.

A ninth command group runs the optional AmiNotis adapter against a private
protocol-v2 test service: absence, owned payloads, bounded retries, duplicates,
malformed replies, queue limits, timeouts and disable cleanup. The launcher UI
fixture separately checks that only explicit scans notify. No user's service
is started or modified. Notification UI policy remains AmiNotis's concern.
