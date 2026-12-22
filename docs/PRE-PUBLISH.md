# Before publishing Beam68

Use the reviewed checkout and the version in VERSION. Keep development changes
in CHANGELOG.md; change the application version only when explicitly requested.
Commit the reviewed source and documentation before publishing. Published tags,
packages, historical inputs and submission receipts stay unchanged unless an
explicit replacement has been authorized.

## Automated gates

- Build into a fresh output directory with the release workflow, then check and
  prepare that same directory. Review release/build.log and build.json; native
  hashes, plugin versions, catalogs, SDK packages, inventories and checksums must
  agree with the reviewed files. Do not reuse stale metadata after source edits.
- Run portable tests, source/sensitive-input checks, rendered website checks and
  the strict native build. A scan cannot establish that all history is secret-free.
- Review the official Aminet rules linked from RELEASING.md. Check rights,
  licences, a real uploader contact, changed content, weekly routine cadence and
  any exact legacy replacement paths. Automated formatting cannot prove these.
- Aminet Short must contain 1–40 printable ASCII characters excluding field name
  and padding. It describes function, not the application name/version/platform.
  Preflight checks headers, Type/Architecture/Distribution, version, LF-only text,
  the 78-column limit, allowed filenames up to 30 characters, exact staged files
  and hashes before uploading. Use the verified LHA writer.

## Native checks

Use [focused native automation](NATIVE_AUTOMATION.md) and the
[manual test plan](TEST_PLAN.md) for changed behavior. Run the
[packaged Installer lifecycle](INSTALLER_AUTOMATION.md) against the previous
published archive and final candidate: resident update, both uninstall choices,
retained-settings reinstall and fresh defaults. Exercise destination failure and
rollback paths when their implementation changes.

Check the actual configured shortcut, background startup, Use/Save reloads,
small-display Preferences and individual plugin settings. Fresh installations
should enable only the six essential local plugins; network plugins stay off.
Where available, notification defaults detect the local AmiNotis service while
preserving explicit user choices and retained settings.

Run native tests sequentially in disposable guests. File-operation-only Installer
QA is additional coverage, not proof of actual startup/shutdown. Record third-party
application/service versions and distinguish local fixtures from live tests.
Keep outcomes, hashes, unresolved checks and limitations with the selected test
output. Dated host/native histories are evidence for their own runs, not approval
of the current candidate. See [coverage limits](../DEVELOPMENT.md#checks).

## Publication review

Review the exact commit/tag, repository access, asset names, checksums and shared
Features/Enhancements/Bugs changelog. GitHub/GitLab releases use the normal stable
release flow. Aminet submission still requires moderation. Website deployment is
separate and uses its reviewed manual-upload package.

Publishing requires explicit authorization and a clean committed checkout.
Build/check/prepare and tests do not publish. See [RELEASING.md](RELEASING.md) for
commands, receipts and recovery from interrupted uploads.
