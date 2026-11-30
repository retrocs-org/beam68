# Before publishing Beam68

Work from the reviewed Git checkout. Commit the final source and documentation
before publication. The current release is 0.7.
Build and verify each new version for its own tag. Keep all published assets,
release history and submission receipts unchanged; do not reuse a released
version number for changed packages.

## Automated gates

- Aminet `Short:` values must contain 1–40 printable ASCII characters, excluding
  the field name and alignment padding. Generation and upload preflight enforce
  the limit before connecting to Aminet. Short describes function, not the app
  name, version or platform.
- Review the official Aminet upload and readme rules linked from RELEASING.md
  before submission. Verify rights/licences and restrictions for all bundled
  material, actual version changes, weekly routine cadence and any exact legacy
  replacement paths. Format validation cannot establish those facts.
- Aminet preflight checks required headers, Type/Architecture/Distribution,
  readable uploader contact, release version, LF-only text, the 78-column limit,
  matching filenames of at most 30 allowed characters, exact staging contents
  and manifest hashes. Archive creation uses the verified LHA writer.

- Run the release build with a fresh output directory, then check that same
  directory. Review its release/build.log and build.json.
- Sensitive-input scanning excludes local settings, editor state, build output
  and publication receipts, and refuses common credential formats and unsafe
  paths. A clean scan cannot prove that no possible secret exists in history.
- Plugin versions, translation catalogs, native build hashes, SDK packages,
  archive contents and checksums must match. Website checks cover rendered PHP,
  navigation, metadata, screenshots and offline release-service behaviour.
- Publishing requires a clean committed checkout and explicit confirmation.
  Never reuse stale build metadata after source or documentation changes.

## Final native checks

Run the [automated real Installer lifecycle](INSTALLER_AUTOMATION.md) for the
previous published archive and current candidate. It drives Novice dialogs in a
disposable AmigaMac guest and checks install, upgrade, both uninstall choices and
reinstall without manual confirmation. Its configured-hotkey check does not
replace a physical keypress check.

1. Using the final installer, test Novice install, update while the resident is
   running, uninstall with Remove settings, and reinstall. Verify six enabled
   local plugins, every network plugin off, no crash, no stale temporary settings,
   background startup and the actual configured shortcut.
2. Confirm Use and Save change the running configuration. Review Preferences on
   a smaller display, including Appearance and independent plugin settings.
3. Wikipedia search/summary and Music Library searches should not need a second
   SYSTEM confirmation. Music playback and other SYSTEM actions retain their
   confirmation. Network requests remain manual and optional plugins stay off
   by default.
4. Use the isolated Installer QA package for file-operation checks. Its saved,
   environment and temporary settings all stay under RAM:Beam68InstallerQA; it
   never stops the live launcher. This is additional coverage, not a substitute
   for actual startup/shutdown testing.

Record actual outcomes and any limitations in BUILD_STATUS.md. Do not claim
physical 68000/minimum-memory certification from host tests or screenshots.

## Publication review

Check the exact commit/tag, repository permissions, asset names, checksums and
release description. GitHub/GitLab releases are normal stable/latest releases.
Use Features, Enhancements and Bugs in the shared version changelog. Aminet uses
a real uploader contact; submission success still awaits moderation. Deploy the
website separately, after reviewing its manual-upload archive.

See [RELEASING.md](RELEASING.md) for commands and replacement/receipt recovery.
Build/check/prepare and automated tests do not push source or publish assets.

## AmiHASS dependency

Use the stable AmiHASS 0.1 release published 18 November 2026 or later. Its
tagged source includes the all-area catalogue template correction required for
entity discovery. Older local builds bearing 0.1 may lack this correction;
update from the published package when catalogue requests fail. The plugin is
optional and disabled by default. See NATIVE_TEST_RESULTS.txt for verification
scope and the distinction between the live test build and published binary.

## 0.5 preparation record — 21 November 2026

The native UI, readiness, settings, clipboard and Aminet fixture checks passed.
The actual published 0.4 installer was upgraded to 0.5; Keep settings, Remove
settings, reinstall and fresh defaults passed. Both uninstall paths stopped an
active test clipboard recorder. See NATIVE_TEST_RESULTS.txt and BUILD_STATUS.md.
Final build/check/prepare must bind these reviewed sources to the final commit;
preparation does not publish a release or submit to Aminet.

Current development gates: [focused native automation](NATIVE_AUTOMATION.md)
and [packaged Installer automation](INSTALLER_AUTOMATION.md), including the
extended matrix for candidates with destination preflight. Keep dated evidence
separate from historical validation and never overwrite published test inputs.

Current 0.7 validation: the published 0.6-to-0.7 extended GUI/Shell lifecycle,
failed-update rollback and final nine-group feature suite passed. Notifications
navigation and 640x200/256/400 layouts passed. See BUILD_STATUS.md and the dated
native evidence. Build once from the reviewed committed source and publish the
same verified packages; never replace the published 0.6 assets.
