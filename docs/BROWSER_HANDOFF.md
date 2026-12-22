# Browser handoff

Wikipedia and standard OpenURL bookmark commands use the browser order and enabled profiles from
OpenURL Preferences. For a running browser it sends an acknowledged ARexx
request; it never edits global preferences or starts another instance after a
delivered request is rejected or times out. If none of the configured browser
ports is present, the configured OpenURL executable handles browser startup.
A custom opener whose executable is not named OpenURL retains its own behavior.

| Browser interface | Profile port | New-tab request |
| --- | --- | --- |
| Native Amiga NetSurf (ReAction) | `NETSURF` | `OPEN "%u" NEWTAB` |
| IBrowse | `IBROWSE` | `NEWBROWSER "%u"` |
| Amelinium | `AMELINIUM` | `NEWTAB "%u"` |
| Tachyon | `TACHYON` | `NEWTAB "%u"` |

Numbered ports such as AMELINIUM.1 are recognized. NetSurf profiles that already
specify OPEN with NEWTAB are retained, including ACTIVE when supported by the
browser version (3.6 or newer). Other NetSurf profiles use the basic NEWTAB
command for compatibility with older native versions. Other browser interfaces
use their profile's new-window command and must implement its syntax correctly.
SDL and MUI NetSurf ports may have different interfaces.

IBrowse decides whether to select the new tab according to its browser preferences;
Beam68 does not change those preferences.

Set the executable and port in OpenURL Preferences, enable the profile, and put
it in the desired position. Show and bring-to-front commands are optional.
Reading a summary does not require OpenURL; opening its full article does.

A successful browser reply acknowledges the command, not completion of page
loading. Network failures inside the browser remain the browser's responsibility.
If a browser does not reply, Beam68 keeps at most one passive outstanding packet
per caller process; it blocks further requests until the reply arrives. Closing
the summary never frees a packet still owned by the browser or signals an exited
task. A request already delivered to the browser cannot be recalled by Cancel.

AmiFire 0.9.617 launched and displayed the local fixture, but did not expose a
compatible AMIFIRE or AMIFIRE.1 ARexx port. That build has no validated automatic
tab-reuse path. Opening through its command-line profile can still start another
instance; choose a browser exposing a supported interface when reuse is required.

Dated browser outcomes are recorded in [native test history](NATIVE_TEST_RESULTS.txt);
each run retains its exact inputs and hashes in the selected output directory. Tests use disposable guests and local pages, not public
Wikipedia availability. Browser applications and OpenURL are separate dependencies.

Protocol references:

- [IBrowse ARexx](https://www.ibrowse-dev.net/documentation/html/arexx.html)
- [Native NetSurf ARexx source](https://github.com/netsurf-browser/netsurf/blob/master/frontends/amiga/arexx.c)
- [NetSurf developer's new-tab example](https://bugs.netsurf-browser.org/mantis/view.php?id=2270)
- [OpenURL profile/API documentation](https://github.com/jens-maus/libopenurl/blob/master/dist/OpenURL/OpenURL.guide)
- [Tachyon ARexx implementation](https://github.com/FreeMEM/tachyon/blob/main/src/dashweb.dash)

## Verified browser versions

Local-page tests passed with native NetSurf 3.12 build 7578, IBrowse 3.1 demo,
Amelinium 2.0.8 and Tachyon 0.13.11-alfa. Each accepted the production handoff,
loaded a second page in the existing browser task and retained the first page.
These checks validate the native interfaces in these versions, not every port
or earlier browser build. AmiFire's protocol limitation is described above.

## Repeatable native checks

Use `scripts/run-browser-qa.py --browser netsurf --inputs INPUTS --output NEW_REPORT`.
Repeat with `ibrowse`, `amelinium`, `tachyon`, `amifire` or `contract`. Set
BEAM68_CC or pass --cc when building. Run sequentially with the desktop closed.
The wrapper copies inputs, runs the launcher in test mode and removes the private
guest afterward; retained reports contain hashes and selected logs only.

INPUTS contains the public OpenURL command as `OpenURL` and its classic library
as `openurl.library`, plus only the selected browser's fresh package:

- `Amelinium` executable and the author's pre-provisioned `fonts` drawer;
- `Tachyon` executable;
- `NetSurfSuite` containing the complete native NetSurf drawer;
- `IBrowseSuite` containing the complete unregistered IBrowse package;
- `AmiFireSuite` containing the complete AmiFire drawer.

NetSurf/IBrowse additionally need the official AmiSSL 6 package as `AmiSSLSuite`.
The test installs its public master/runtime libraries only in the copied guest.
Use fresh packages, not personal browser drawers, profiles or registration keys.
Amelinium's first-run language/screen choices are supplied in the private copy.
The browser profile uses a 68060 and 128 MB for external application requirements;
this is separate from Beam68's limited-memory 68020 performance checks.
`contract` needs no browser application. AmiFire PASS records startup/protocol
inventory and must not be interpreted as successful tab reuse.

Standard bookmark templates such as `OpenURL "{url}"` or
`"C:OpenURL" "{url}" NEWWIN` share the tracked handoff. The launcher stays
responsive while awaiting a reply and records launch history after success.
Other executable names, extra custom flags and non-HTTP URL schemes keep the
configured command's original behavior. Beam68 does not rewrite user templates.
The optional `--browser bookmarks` check exercises the actual production bookmark
launch path, including a failed reply followed by a successful retry.

Real-browser tests require the wrapper's isolated mode. The whole disposable guest
owns the temporary in-use OpenURL profile; destroying that guest removes it.
The test does not restore profiles while a third-party browser is still starting,
which can block inside the external OpenURL runtime. No desktop profile is touched.
