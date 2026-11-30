# Automated Installer checks

Run `scripts/test-installer.py` from the Beam68 checkout. It builds a native
QA runner and drives the **unmodified Install scripts from the two archives**
in a fresh test profile using `/Applications/Amiga Workbench.app`.
There are no manual Proceed, Update, Keep settings or Remove settings steps.

Only one Workbench session can run at a time. Close the desktop session when it
is safe before running the test. The launcher must already have its normal
Workbench/ROM prerequisites; see the AmigaMac `docs/QA.md` guide.
The Installer checks themselves do not contact a network service.

## Run the published 0.5 to 0.6 regression

The local release directories below must contain the original published archives.
The explicit hashes identify those immutable packages, rather than rebuilt copies.
Use a new output directory for each invocation.

```sh
BEAM68_CC=/path/to/m68k-amigaos-gcc \
BEAM68_LHA=/path/to/lha \
python3 scripts/test-installer.py \
  --previous-archive outputs/release-0.5-final/Beam68-0.5.lha \
  --previous-sha256 a950366a2a5e501c9d7d770aa4f1a6eaec700cf2000c70d6f5f7f3b2356ef54b \
  --previous-version 0.5 \
  --current-archive outputs/release-0.6-20261127-candidate/Beam68-0.6.lha \
  --current-sha256 4dea84ce6a2006908a35a9186e5751690f0a71709b1f4a30eb3b6e0173c81659 \
  --version 0.6 \
  --output outputs/testing/installer-next-run
```

For a new release, supply its candidate archive, version and reviewed manifest
SHA-256 as the current inputs; use the preceding published release as previous.
The script accepts explicit `--launcher`, `--cc`, `--lha`, `--workbench` and
`--timeout`/`--network nat|bridged` overrides (NAT by default). The default guest
uses Workbench 3.2.3. Configure `BEAM68_CC` and `BEAM68_LHA`,
pass `--cc`/`--lha`, or put those tools on PATH. Run configurations sequentially.

## Coverage

1. Fresh Novice installation of the preceding package, including its final screens
   and a query of the actual resident version.
2. Seed distinct saved/session settings, a custom palette, plugin choices, aliases,
   snippets, an edited theme and plugin settings.
3. Update using the current package while the old resident is running. Check the
   new resident version and unchanged protected file hashes and settings.
4. Uninstall with Keep settings; verify the program, Preferences, startup entry
   and resident are gone while configuration remains.
5. Reinstall and verify kept settings.
6. Uninstall with Remove settings; verify saved/session configuration and backups,
   seeded plugin settings and a seeded query-cache file are removed.
7. Fresh reinstall; check the new resident version, default Mocha,
   Ctrl+Alt+Space, the six essential local plugins enabled and all others disabled.
   Stop the resident and close the disposable guest automatically.

An empty settings drawer may remain because of the live ENV handler. The test
checks removal of settings and seeded cache files, rather than requiring that
empty directory to disappear.

## Isolation and evidence

Archives are SHA-256 checked and their member paths, sizes, duplicates and CRCs
validated before and after extraction. Historical 0.5 FF directory separators
are accepted for testing without changing the original archive.

Only the small input fixture folder is mounted as Builds, using AmigaMac's
`--test` mode, which copies the Workbench profile and inputs. No QA drawer is
written to the persistent Builds directory. Native entry points require a
per-run marker that also appears in the disposable startup script. Do not run
these test executables from a normal desktop guest: their purpose is to install
and remove Beam68 within the copied guest.

Reports include `installer-qa.json`, archive and QA-source hashes, the native
assertion log, Installer-driver actions and the launcher's JUnit/JSON results.
The exit status is nonzero on failure. Temporary inputs and the copied licensed
OS profile are removed after the run; compact reports remain at `--output`.

The driver sends native Intuition gadget notifications to the recognized
Installer windows. This tests Installer dialog decisions and real file/resident
behaviour. It does **not** certify physical mouse/keyboard delivery, actual
hotkey presses, every screen layout or real hardware. Advanced choices require the extended
matrix described below.
Keep those checks separate where relevant. No release is published by this tool.

## Extended candidate matrix

For a newly built candidate containing CHECKINSTALL, add `--extended` to run the
lifecycle followed by Intermediate/Expert installation, initial cancellation,
invalid-path checks and full/write-protected destination rejection. Use
`--extended-only` to run just the matrix. The bad-destination tests use a private
recoverable RAM disk in the disposable guest; they never format a user disk.
The test verifies autostart choices, installed program bytes and absence of
partial installation/settings after rejection. Old published packages predate
the preflight command and cannot serve as this extended matrix's current input.

The production preflight checks package size plus conservative filesystem
headroom against the destination before stopping Beam68 or copying files.
It also rejects unavailable or write-protected destinations. This is not a
rollback guarantee for a disk that fills or disappears during installation.

## Staged updates and recovery

Both Installer updates and the Shell installer use the control utility's bounded
file journal. An update stages and checks each replacement before moving the
previous file aside. A flushed journal record precedes each file mutation.
Startup entries, install-location records and live/saved configuration changed
outside ordinary copies are snapshotted. Catalogs and bundled default settings
are included. Commit checks replacement hashes, writes the commit marker, then
cleans backups. Normal Beam68 startup is blocked until the journal is resolved;
Installer uses its internal readiness-start argument before committing.

If interrupted, rerun the installer with the same destination. Recovery stops
a resident before restoring uncommitted changes. A committed journal only needs
cleanup. Changed files that cannot be identified as the installer replacement
are retained under `.b68-cNN` names. If recovery reports an error, retain the
journal/backups and fix the storage problem before retrying. Do not run two
installers concurrently or manually delete pending recovery files.

The journal has 256 records and conservative path/file bounds. It checks file
contents and preserves permissions where supplied by the filesystem. It does
not promise recovery from a failed disk or certify physical power-loss ordering.
The automated matrix includes five injected native replacement interruption
points, partial journal records, conflicting edits and legacy file-to-drawer
recovery. The real Shell test removes a late source file in copied inputs and
checks that earlier overwritten installed files are restored.

## Notification defaults

GUI installation at every level and the Shell installer check the local AmiNotis
service only when creating saved settings. The helper adds AMINOTIS=YES or NO
when the key is absent, preserves explicit values and unrelated file bytes, and
stages its change before renaming. ENV lazy reload is accepted only for bytes
identical to the staged replacement. No service is started and no request is sent.
Existing saved settings skip initialization, including a user's disabled choice.
The native matrix uses a private service-presence port for fresh GUI/Shell
installation, disables delivery through saved/live settings, and updates while
the port is still present to verify that off stays off.
