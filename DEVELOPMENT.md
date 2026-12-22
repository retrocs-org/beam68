# Beam68 development

## Build

Use a configured vbcc/NDK toolchain or AmigaDev GCC/libnix:

```sh
BEAM68_CC=/path/to/m68k-amigaos-gcc ./scripts/build-amiga.sh all
BEAM68_VBCC=/path/to/vbcc-ndk ./scripts/build-amiga.sh all
```

The build targets 68000. GCC uses `-m68000 -mcrt=nix20`; vbcc expects an
`aos68k` configuration with local include and library paths. Compiler and
licensed operating-system files are not included.

`BUILD-PROVENANCE.json` records source, compiler options and executable hashes.
`python3 scripts/build-provenance.py verify` checks that the files agree.

## Checks

`make host-test` runs the portable C programs and Python checks. PHP CLI is
required for website rendering checks; set BEAM68_PHP if it is not on PATH. In a source-only
checkout without built executables, use `BEAM68_SOURCE_ONLY=1 make host-test`.
This mode checks package metadata with explicit fixtures; it does not certify
native executables. Normal distribution checks still require runtime files.

For memory checks on macOS:

```sh
make HOST_CC='cc -fsanitize=address,undefined -fno-omit-frame-pointer -g -Wno-deprecated-declarations' host-test
```

The deprecation override covers legacy C89 declarations in the host SDK.
Tests, native builds and packaging are run locally with the release script.
No GitHub Actions or GitLab CI jobs are configured for source or tag uploads.

`BEAM68_CC=/path/to/m68k-amigaos-gcc scripts/build-native-qa.sh` builds test tools
under build/. Run them only in an isolated AmigaOS test installation:

- Beam68ReleaseQA checks preset recovery, independent configuration persistence
  and a synthetic matcher workload in newly reserved T:Beam68QAxx drawers.
- Beam68RexxProbe TIMING, INDEX or PLUGINS reads live launcher diagnostics.
- Beam68SlowHost provides a test-only DOPUS.1 port with one deliberately late
  reply. It executes no host commands and refuses to replace an existing port.

See [focused native automation](docs/NATIVE_AUTOMATION.md),
[browser handoff checks](docs/BROWSER_HANDOFF.md),
[Installer automation](docs/INSTALLER_AUTOMATION.md) and the
[manual test plan](docs/TEST_PLAN.md) for native validation.

Each run records its exact inputs, hashes and outcomes in its selected output
directory. Those reports and publication receipts establish what was checked;
a passing build does not certify every supported OS, physical input or a
minimum-memory Amiga. Keep limitations and uncompleted checks with the run.
[Host](docs/HOST_TEST_RESULTS.txt) and [native](docs/NATIVE_TEST_RESULTS.txt)
records are dated historical evidence, not a current release approval.

Physical 68000/minimum-memory systems, removed media, stalled filesystem handlers
and third-party application variants need separate validation. Browser checks
use local pages and do not establish live Wikipedia/network availability. Only
claim a translated layout or browser version that was actually exercised.

## Stage and package

`./scripts/build-install-amiga.sh /path/to/staging` performs a fresh build and
stages runtime files under a Beam68 subdrawer. It requires an explicit path or
BEAM68_STAGE_DIR. Choose a separate destination for isolated tests.

`python3 scripts/package-release.py` verifies native hashes and creates
a versioned project ZIP beside the checkout, including source, runtime files and public-web.
It does not publish a release or deploy the website. Build output under build/
is excluded from release archives and ignored by Git.

## Unified release workflow

Use `python3 scripts/release.py plan`, then `build`, `check` and `prepare` to
produce reviewed source/LHA/website packages under outputs/. Publication is
separate and requires an explicit confirmation flag. See docs/RELEASING.md for
external project settings, 1Password/environment credentials, source-only pushes,
tag checks, staged assets, receipts and interrupted-upload recovery.
