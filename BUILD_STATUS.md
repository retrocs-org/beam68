# Beam68 validation status

## Current version: 0.7

Prepared 30 November 2026. The complete portable/release suite, sensitive-input
checks, catalogs, help links, website rendering/metadata, independent plugin
versions and strict m68000 build (23 binaries) passed. Release descriptions are
the complete 0.7 changelog. Aminet metadata was checked against the official
upload/readme rules on 30 November; Short is 29 characters and lines fit 76 columns.

The final native feature suite passed all nine command groups. It includes the
new Notifications sidebar, preserving pending choices across page changes,
settings search and 640x200/256/400 Preferences layouts. Sliced matching,
saved-search edits, text preview, retained transfers, resumable HTTP fixtures
and AmiNotis local v2 transport/cancellation/timeout checks passed.
Reports: outputs/testing/0.7-release-features-final/ and 0.7-validation/.

The unmodified published 0.6 archive was upgraded to the 0.7 candidate. The
extended packaged GUI/Shell matrix passed 78 assertions: resident update,
both uninstall choices, reinstall/fresh defaults, six enabled local plugins,
network tools disabled, configured shortcut, Intermediate/Expert paths and
bad/full/write-protected destination checks. Native journal interruptions and
a real missing late Shell input restored earlier files; the recovered 0.7
launcher started. Report: outputs/testing/0.7-release-installer-final/.

Before the version-only change, the same search implementation on the 68020
no-expansion guest measured a maximum matching slice of 40.554 ms and complete
queries up to 2.495 s. During a 512-file scan, search/render samples had median
54.428 ms, p95 91.596 ms and maximum 101.676 ms; the longest scan step was
631.082 ms. Budgets remain cooperative. Synchronous filesystem calls and total
broad-query completion time remain limitations. Physical input, minimum-memory
hardware and real user notification popup policy are outside this validation.
Report: outputs/testing/next-eight/lowend-final/.

Published older release archives remain unchanged. Production release metadata
binds the reviewed commit, exact files and hashes. Publication receipts are kept
separately under the chosen release output directory. Website deployment is a
separate operation. Historical validation follows.

Updated 29 November 2026. Unreleased development changes are tracked separately
from immutable published 0.6 assets. The published 0.5-to-0.6 lifecycle passed;
see the dated Installer result below. Current feature checks passed all eight
native command groups, including Preferences search, drawer-rule transactions,
named searches, result details, small-screen layouts and validated Aminet resume.
The final packaged lifecycle and extended Intermediate/Expert/cancellation/
destination matrix passed 70 assertions with installed-byte verification.
Reports: outputs/testing/eight-features-verified/ and eight-final-installer-2/.

A no-expansion 68020 profile reported 10,481,664 total bytes. During a 512-file
incremental scan, 25 search/render samples had median 53.8 ms, p95 85.7 ms and
maximum 100.9 ms; the longest scan step was 731.4 ms. With 2,000 synthetic
items, median search/render was 991 ms and p95 2,234 ms. Broad-query latency
remains a limitation. These guest measurements do not certify physical input
latency or minimum-memory hardware. Report: outputs/testing/eight-lowend-qa-1/.

Historical 24 November scope follows. Host tests and native Workbench 3.2.3 / 68020 / 8 MB
checks passed for incremental subdrawer notifications, sibling-safe reconciliation,
immediate exclusions, indexed/plugin selection identity and vanished-target
guards, preview isolation, and explicit Open with WBStartup arguments.
Preferences layouts passed at 640x200, 640x256 and 640x400; all eight bundled
settings files passed validation/save/reload checks. Calculator 0.3 adds
C/F/K and finer small-value results without an FPU requirement.

The fixed 2,000-item, 25-query comparison in before/after/after/before order
reduced total search time by about 3% in the controlled 68020 guest. These are
not physical-hardware timings. Raw selected logs and timing data are under
outputs/testing/0.6-enhancements/. Native binaries are built for 68000.
The published-0.5-to-0.6 installer check was completed on 29 November below.

## Published 0.5 validation

Prepared 21 November 2026. The full host suite, sensitive-input/source checks,
translation freshness, independent plugin versions and strict m68000 native
build passed. Native Workbench 3.2.1 / 68060 checks covered result menus,
categories, inline completion, compact/detailed rows, dependency readiness,
read-only AmiHASS status tests, all eight plugin settings transactions, clipboard
recording lifecycle and Aminet completion fixtures. Preferences bounds and
launcher geometry were checked on small screens.

The actual 0.4-to-0.5 installer upgrade preserved settings. Both uninstall modes,
reinstallation and fresh defaults passed, including stopping the active test
clipboard recorder. Fresh defaults enable six of 19 plugins, keep network and
Clipboard Tools off, and retain Ctrl+Alt+Space. Reports are under
outputs/testing/0.5-release/. Physical 68000/minimum-memory and every translated
layout remain outside this validation. The historical results below apply to 0.4.

## Released 0.4 validation

Updated 18 November 2026. The application version is 0.4; release preparation and the final installer lifecycle checks passed.
The 0.3 validation results below are historical. On 18 November, native 0.4
640x200 gadget geometry and all seven declared plugin-settings transactions
passed. A SHA-256-verified published 0.3 package was installed and upgraded to
0.4; native assertions confirmed user files, an edited theme, an additional
plugin and autostart preservation. See docs/NATIVE_TEST_RESULTS.txt for scope. Plugins have
independent versions; the current inventory contains 19 bundled plugins.

The final 0.4 installer passed Novice fresh install, resident update, uninstall
keeping settings, reinstall, uninstall removing settings and fresh reinstall in
a disposable Workbench 3.2.1 / 68060 guest. Final defaults contained 19 plugins,
exactly six essentials enabled, network plugins disabled and Ctrl+Alt+Space.
The resident reported 0.4 and shut down cleanly. These results do not extend
the physical-machine or minimum-memory validation scope.

## Automated release checks

The release build runs portable C/Python checks, translation freshness, the
sensitive-input scan, independent plugin-version checks, native 68000 compilation
with warnings treated as errors, SDK validation, archive inventory and checksum
verification. Publishing requires a clean committed checkout and release metadata
matching the exact source fingerprint. Rebuild after changing source or release
documentation; an older output directory is not ready merely because its binaries
still run. Use one output directory for build, check, prepare and publish.

The latest results are recorded in the selected output's release/build.log and
build.json. These local checks do not publish packages or change tagged releases.
No automatic GitHub Actions or GitLab CI configuration is included.

## Native observations

- The running launcher and native Preferences have been exercised during 0.2
  development, including actual running-version reporting and plugin loading.
- Live Wikipedia search and its native summary window were exercised on
  16 November. File Finder, Date Utilities, Calculator and Memory results were
  captured from the running application. Screenshots describe features and are
  cropped to application windows; they are not certification of every workflow.
- Earlier native Aminet checks covered search, readme parsing, complete archive
  transfer, response-size rejection and cancellation cleanup. The progress
  window and launcher handoff were also observed during development.
- Disposable Workbench 3.2.1 / 68060 recovery tests passed on 16 November: disk-full
  writes, failed renames, truncated presets, settings reload/removal, allocation
  recovery, interrupted cache saves and request admission. Those earlier network
  checks were deferred; later live AmiHASS checks are described below.
- Portable regressions cover bounded requests, stale replies, timeouts, low-memory
  recovery, interrupted cache-save recovery and confirmed Use/Save reloads.

On 18 November, direct native programs verified stable result identities,
separate plugin query histories, safe query favorites and cache compaction,
Aminet completion/retry/cancellation fixtures, and AmiHASS behavior and transport
recovery. Direct live AmiHASS checks passed authenticated connection, discovery,
authorized light control and confirmed restoration using the corrected service.
Fixture tests simulate external viewer/installer launches; they do not certify
all third-party archive handlers. See docs/NATIVE_TEST_RESULTS.txt for details.

## Installer checks and limits

Fresh installs must enable exactly Calculator, Clock, Memory, File Finder,
System Commands, and Assigns and Volumes. All network and other optional plugins
start disabled. Updates preserve explicit settings. Removing settings clears
T:Beam68 configuration and its backup, preventing an old session override.

The isolated Installer QA package redirects saved, live and temporary settings
into its own RAM tree. It checks the bundled registrations and all default activation
states. Its file-operation tests deliberately do not certify real launcher
startup/shutdown. The real 0.3 graphical installer was exercised through Amiga Workbench's
supported disposable test mode on Workbench 3.2.1 / 68060 on 16 November.
Fresh Novice installation, update, uninstall keeping settings, reinstall,
uninstall removing settings and final fresh installation passed across resumed
test sessions. The checks verified installed files, a responding 0.3 resident,
shutdown before uninstall completion, settings retention/removal, and all 18
plugin defaults. The final clean installation enabled exactly six essential
plugins and restored Ctrl+Alt+Space. The user confirmed opening, Escape hiding
and reopening with that shortcut. Remove-settings uninstall returned normally
and the subsequent installation completed without the reported crash.

This historical run validates Novice maintenance paths. Intermediate/Expert
choices and small-display Preferences passed later checks described above.
Upgrade from every older layout remains outside the exercised scope. The saved desktop was not used as the test target.

Physical 68000/minimum-memory testing, every supported OS version and translated
layout, third-party players, Directory Opus interoperability, real full disks and
interrupted installations remain separate validation work. Capability labels do
not isolate native code. See docs/TEST_PLAN.md for the current regression checklist.

## Website and release assets

The PHP website has current feature descriptions, a simple plugin inventory,
feature-captioned application captures and automatic published-release downloads.
Its source is public-web/. Deploy it manually to https://beam68.retrocs.org/.
Website updates do not replace already published 0.2 application packages.

GitHub and GitLab receive the versioned LHA and plugin SDK ZIP, each with a
SHA-256 file. Aminet receives Beam68.lha and Beam68.readme without a version in
the filenames. All bundled native plugins use public Protocol 1. Publication
instructions and recovery procedures are in docs/RELEASING.md.

## 0.6 cache and lifecycle polish — 26 November 2026

The full host suite and strict native 68000 builds passed. Disposable
Workbench 3.2.3 / 68060 testing passed 231 assertions for cache isolation
and supporting-file refresh, late replies and request capacity, visual reload
without scan/watch restarts, and disconnected-assign recovery. The synchronous
runner guards both parent and child stacks. Selected reports are under
outputs/testing/0.6-cache-polish/. Physical media removal and stalled filesystem handlers remain outside
this run. The separate published 0.5-to-0.6 upgrade passed on 29 November. No release was published and no website was deployed.

## Scale and case-sensitive checks — 26 November 2026

Exact path-component validation now covers runtime inventory, plugin commands,
guides/icons, configuration plugin registrations and fixed Installer sources.
Source includes are checked, and case-colliding archive/source paths are refused.
Independent case-sensitive APFS extraction, source/runtime reference checks,
Installer path checks, rendered website checks and a strict native launcher build
passed. Selected evidence is in outputs/testing/0.6-scale-case/.

The extended native stress benchmark passed on 27 November using disposable
Workbench 3.2.3 / 68060 with 64 MiB: all 2,000, 10,000 and 50,000 synthetic
items restored from cache. Median search-plus-render times were 15.9, 77.1
and 384.3 ms; p95 was 42.0, 199.1 and 909.6 ms respectively. These are
synthetic guest measurements, not physical key-to-display or OS startup timing.
The released index setting stays capped at 2048. Selected logs, JUnit and
machine-readable metrics are in outputs/testing/0.6-scale-case/.

## Automated published Installer lifecycle — 29 November 2026

The outstanding real published 0.5 to 0.6 upgrade has passed using unmodified,
checksum-verified archives. A reusable native driver now operates the Novice
Installer dialogs in the disposable AmigaMac guest without manual steps.
Two final runs passed install, upgrade with an active resident, both uninstall
choices, retained-settings reinstall and fresh defaults. Saved/session config,
custom palette and plugin choices were preserved on update; Remove settings
removed seeded files and cache data. Final defaults kept only the six essential
local plugins enabled, with every network plugin off and Ctrl+Alt+Space retained.
The complete host suite and strict native builds passed.

See [Installer automation](docs/INSTALLER_AUTOMATION.md) for the one-command
procedure and coverage limits. Compact reports and JUnit are under
outputs/testing/automated-installer-20261129-verified/. The copied licensed guest
and inputs are removed automatically; no Installer QA drawer remains in Builds.
No published asset was rebuilt or resubmitted. Physical input remains a separate
check; advanced modes passed the later extended development-candidate matrix.
