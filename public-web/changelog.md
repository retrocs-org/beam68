# Website changelog

Website changes are tracked separately from the application’s CHANGELOG.md in the repository root.
Version headings correspond to the application version documented by the site;
they do not indicate that the website has been deployed.

## 0.8 (in development)

### Bugs

- Release the CurlHandle without the obsolete curl_close call, avoiding PHP 8.5 deprecation output during live release fetches.

- Use the validated latest GitHub release for the homepage heading as well as downloads and footer; omit unknown versions instead of using a separate source-version constant.

- Document launching icon-only Workbench projects through their default tools.

- Link the application fixes for [browser article handling (#1)](https://github.com/retrocs-org/beam68/issues/1) and [search-line clipping (#2)](https://github.com/retrocs-org/beam68/issues/2), and update the Wikipedia plugin listing to 0.12.

### Enhancements

- Keep six common questions on the overview and share the full FAQ through a new Help page, with first-run steps, troubleshooting, dependency guidance, navigation and sitemap coverage.

- Replace obsolete build-status links and dated compatibility claims with durable development/testing documentation.

- Describe shared bookmark browser handoffs, translated Wikipedia controls, specific request errors and Copy actions; synchronize affected plugin versions.

- Update Wikipedia plugin information for cancellable summaries and browser tab handoffs.

## Corrected 0.7 packages — 30 November 2026

### Enhancements

- Explain service-aware notification defaults for new settings and preserving explicit user choices.

### Bugs

- Document the follow-up fix for startup indexing feedback, stable background search rows and selection handling.

## 0.7

### Features

- Describe optional AmiNotis notifications for download results and manually requested indexing results, with quiet automatic scans/cancellations and local service presentation rules.

- Document 0.7 work on local text previews, editable saved searches and retained Aminet downloads in the application guides.


### Enhancements

- Refresh feature FAQs for retained Aminet transfers, saved-search editing, per-drawer rules, result inspection, AmiNotis and interrupted-update recovery.

- Update the Preferences documentation for the dedicated Notifications section.

- Synchronize independent plugin versions with the release manifests; website deployment remains separate.

## 0.6

### Features

- Describe result actions, search categories, two-line results and local completion.
- Document Calculator unit and temperature conversions.
- Describe optional clipboard history, plugin readiness checks and Aminet transfer feedback.

### Enhancements

- Clarify plugin RAM-cache validation, cancellation limits and unavailable-volume recovery in the feature FAQ.

- Keep the plugin inventory and descriptions aligned with the bundled manifests.
- Include Music Controls support for HippoPlayer, AmigaAMP and EaglePlayer 2.
- Maintain a separate website changelog with Features, Enhancements and Bugs sections.

### Bugs

- Read the footer’s published version from the same validated GitHub latest-release snapshot as the download page, instead of a fixed version label.
- Omit the footer version when release information is unavailable rather than showing an outdated fallback.
