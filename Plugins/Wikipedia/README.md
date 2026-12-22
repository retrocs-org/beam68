# Wikipedia 0.10

Enable Wikipedia in Beam68 Preferences -> Plugins, then Use or Save.
Type `wiki:Amiga` and press Enter. Select a result and press Enter to choose
it, then Enter again to read its summary in a separate native window.
Open article follows the selected OpenURL browser profiles and requests a new
tab in supported running browsers, leaving the current page available. Close or Escape closes
the summary; Beam68 remains available through its hotkey.

The summary window appears immediately with an activity indicator. Cancel or
Escape stops the pending downloader and closes the window after it exits.
Failures keep the window open with Retry. A successful request shows a scrollable
excerpt, source and licence; the layout also fits a 320x200 screen.

Open article tracks the OpenURL command and reports failure codes. It disables
repeated handoffs while that command is pending and briefly after acceptance.
“Article sent to browser” means OpenURL accepted the request; it does not confirm
that the browser finished loading the page. A custom downloader or URL opener
must respond to Ctrl+C; Beam68 waits for it to exit before releasing its code.
A browser that does not reply is reported without launching another instance.

Plugin Settings select the Wikipedia language, HTTPS-capable curl executable
(default C:curl), and OpenURL executable (default C:OpenURL). A running TCP/IP
stack is required. Search and summary requests do not require a second
SYSTEM confirmation; Open article remains an explicit button. The plugin is disabled by default and searches run on Enter.
Search terms and selected article identifiers are sent to the chosen Wikipedia
language edition. HTTPS certificate checks stay enabled. No account is needed.

The MediaWiki Action API supplies at most eight results and an introductory
plain-text excerpt. Requests have time and response-size limits. Temporary
files are removed after parsing; only one summary window is allowed at once.
Latin-1 letters are retained; unsupported Unicode characters are replaced.

Code: MIT. Text: Wikipedia contributors, CC BY-SA 4.0 unless otherwise noted.
The summary includes its source article and licence links; text is shortened
and adapted for the native display. See the full article and history for attribution.

API documentation: https://www.mediawiki.org/wiki/API:Search
Extracts: https://www.mediawiki.org/wiki/Extension:TextExtracts
Licence: https://creativecommons.org/licenses/by-sa/4.0/
User-Agent: https://foundation.wikimedia.org/wiki/Policy:Wikimedia_Foundation_User-Agent_Policy

OpenURL reuses browsers through their configured ARexx ports. In OpenURL
Preferences, put the preferred browser first, set its port and its command for
opening a URL in a new window/tab, and save the profile. For Amelinium, use
port `AMELINIUM` (OpenURL finds numbered ports such as `AMELINIUM.1`) and
new-window command `NEWTAB "%u"`. Use the browser's documented new-tab command
for other browsers; do not assume their command syntax is identical. A blank
or incorrect port can make OpenURL start another instance. Other browsers use the
profile's new-window command, so whether this creates a tab or a window depends
on that browser/profile. Beam68 does not change global OpenURL preferences.

OpenURL documentation: https://github.com/jens-maus/libopenurl/blob/master/dist/OpenURL/OpenURL.guide
Amelinium commands: https://os4depot.net/?function=showfile&file=network/browser/amelinium.lha

Tachyon uses port `TACHYON` and new-window command `NEWTAB "%u"`.
Its ordinary `OPEN` command can depend on browser preferences; the explicit
new-tab command avoids replacing the current page. See the browser documentation:
https://github.com/FreeMEM/tachyon/blob/main/src/dashweb.dash

When the configured tool is OpenURL, Beam68 follows its enabled browser profiles
in order. A running browser receives a correctly identified ARexx message,
and Beam68 checks its reply. Native NetSurf uses OPEN with NEWTAB; IBrowse uses
NEWBROWSER; Amelinium and Tachyon use NEWTAB. Other browsers use the profile's
new-window command. This avoids
legacy OpenURL command delivery that some strict ARexx hosts reject. Profile
show/front commands are honored; global browser preferences are never changed.
A browser that rejects or does not reply to a delivered command does not cause
a second instance to be started. With no configured browser running, the selected
OpenURL executable handles startup. Explicit custom opener tools keep their own
behavior.

For native Amiga NetSurf use port `NETSURF` and new-window command
`OPEN "%u" NEWTAB` (`ACTIVE` may be added on NetSurf 3.6 or newer). For IBrowse use port `IBROWSE` and
`NEWBROWSER "%u"`. NetSurf's SDL/MUI ports may expose different interfaces.

AmiFire 0.9.617 opened the local test page but exposed no AMIFIRE/AMIFIRE.1
ARexx port. Automatic tab reuse cannot be promised for that build. See
[the browser compatibility notes](../../docs/BROWSER_HANDOFF.md) for validation
scope and setup. Browser applications and openurl.library are not bundled.

## Copying and request errors

Use Copy > Summary (Amiga+C) to copy the complete displayed excerpt with its
source and licence attribution, or Copy > Article link (Amiga+L) for the URL.
These actions stay disabled until a summary is available and never open a browser.
The window, menu and status messages follow the system language, independently
of the article language selected in plugin Settings. English, German and Swedish
are included. Missing catalog entries fall back to English.

Request failures distinguish DNS, connection, timeout, HTTPS negotiation,
certificate verification, HTTP errors, local writes, memory and the response-size
limit. Clock/CA issues never cause certificate verification to be disabled.
The downloader's identification uses the generated PLUGIN_VERSION value.
