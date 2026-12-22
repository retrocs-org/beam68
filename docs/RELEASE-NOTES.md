Beam68 0.8 — in development.

## Bugs

- Allow icon-only Workbench projects to launch without misidentifying their absent data file as an unavailable volume.

- Reuse configured running browsers when opening Wikipedia articles, with new-tab requests. ([#1](https://github.com/retrocs-org/beam68/issues/1))
- Fix clipped text in the search line. ([#2](https://github.com/retrocs-org/beam68/issues/2))

### Enhancements

- Simplify the README to an overview and quick start; keep detailed setup, troubleshooting and integration requirements in the manual, Help and dependency reference.

- Remove the unused Preferences catalogue window and test-only parser linkage; retire obsolete packaged test scripts and duplicated build-status documentation.

- Use the shared acknowledged browser handoff for standard OpenURL bookmark commands; preserve custom URL command templates.
- Distinguish Wikipedia DNS, connection, timeout, HTTPS, certificate, HTTP, storage and memory failures without disabling certificate verification.
- Translate Wikipedia's window, Copy menu and handoff messages into German and Swedish.
- Copy the full summary with source/licence attribution, or its article link, from the Copy menu.
- Exercise partial summary creation and browser allocation failures, including cleanup and successful recovery.
- Generate the downloader identification from the independent plugin version to prevent stale version strings.

- Show Wikipedia summary loading progress, with Cancel, Retry and clear request errors.
- Report browser handoff results and block repeated requests while a handoff is pending.
- Add explicit native NetSurf and IBrowse tab handoffs, alongside Amelinium and Tachyon.
- Fit Wikipedia summaries on narrow screens with wrapped text and scrollable attribution.
- Adapt search-line spacing to the selected font and resized window.
- Reduce repeated fuzzy matching work and clock checks during indexed searches.
