# Beam68 0.8 Preferences (in development)

Open Beam68Prefs from SYS:Prefs or press F5 in the launcher.

## Seven sections

| Section | Controls |
| --- | --- |
| General | Startup, hotkey, behaviour, source and resource options |
| Indexing | Shared directories, exclusions, file patterns and finite or unlimited depth |
| Plugins | Enable/disable, priority, independent versions, details, settings and import |
| Appearance | Themes, text and readability, window layout |
| Favorites | Pin programs and organize groups such as `fav:games` |
| Application shortcuts | Extra search keywords and custom named launch actions |
| Notifications | Optional AmiNotis delivery, event coverage and service requirements |

The sidebar abbreviates Application shortcuts to App shortcuts. Automatic
application discovery is configured under Indexing; shortcuts customize individual
programs. Escape hides the launcher, leaving its resident hotkey available.

## Defaults and optional integrations

A fresh installation enables Calculator, Clock, Memory, File Finder, System
Commands, and Assigns and Volumes. All other bundled plugins start disabled.
Network plugins, including Aminet Browser and Wikipedia, are always opt-in on
fresh installations. Updates retain explicit saved choices.

Every installer mode installs all bundled packages. There is no plugin-selection
step. Novice uses automatic defaults; Intermediate and Expert expose destination
and startup choices. Existing installations offer update or uninstall. Uninstall
lets you keep or remove settings, including temporary settings when removing them.

WHDLoad uses the shared indexing roots, exclusions and depth. Enabling it starts
background game discovery and provides game launch actions. Music Library owns
music indexing and player configuration. DOpus owns Directory Opus configuration.
ARexx Runner owns macro execution; see each plugin's documentation for dependencies.
Wikipedia shows search results and native article summaries; it requires curl with
HTTPS support. Aminet shows download progress and supports cancellation.
A successful download-window handoff hides the launcher without stopping it.

## Plugin controls

The list shows priority, name, independent version, state and trigger. Priority
up/down reorder plugins and update their numbers. Toggle changes activation.
Import accepts additional plugin packages. Remove is disabled for bundled plugins.
Settings is disabled when a plugin has no settings. Typing preview is disabled
when unsupported; supported previews have an enable control and numeric delay.
Details shows plugin information together in a larger window.

Plugin settings have their own window, Save and Cancel. These controls apply only
to that plugin; they do not close or save unrelated main Preferences edits.

## Use, Save and Cancel

Use applies the main configuration for the current session. Save applies it and
also persists it across restarts. Both wait for confirmation from a running
launcher. If applying fails, the window stays open and reports the failure.
Cancel discards unapplied main-window edits.

Temporary Use configuration is read from `T:Beam68/Beam68.cfg` before ENV: and
ENVARC:. Persistent settings are under `ENVARC:Beam68`. Removing settings during
uninstall clears temporary configuration and its backup too, so it cannot override
a later fresh installation. Updates that keep settings retain user choices.

## Palettes

Mocha is the default theme. Rose is the reddish theme previously named Custom.
Every theme has an editable palette and Restore original palette. Imported and
exported theme files use five RGB colours; restoring one theme does not reset
another theme's saved palette.

## Read-only plugin requests

Wikipedia searches and summaries, and Music Library searches, run when explicitly
requested without an extra SYSTEM confirmation. Music playback still asks for
confirmation. Automatic previews remain unavailable for these SYSTEM integrations.

## 0.4 compact layouts and plugin settings

Indexing uses a Directories / Scan options selector. Switching between these
views preserves depth, exclusions and unsaved edits. Plugin controls and settings
rows use compact spacing on short screens. Plugin Details explains integration
requirements; missing TCP/IP and the Wikipedia downloader produce local guidance
before a request starts. This does not certify internet connectivity or HTTPS
compatibility. OpenURL remains optional when reading summaries.

Plugin Save commits only that plugin's file and notifies the resident to reload
plugins. It does not save unsaved parent Preferences edits. Cancel and Escape
close the plugin dialog without writing. Unrecognized settings and comments are
preserved during Save. A write failure leaves the dialog open for correction.

## Reviewing plugin imports

Import reviews the plugin identity, version, author, declared access and target.
Updates identify upgrades, same-version reinstalls and downgrades. A second
review shows the file count, total bytes and up to six file paths; larger
inventories are explicitly marked as partial. Cancel either step to leave the
installation and registration unchanged. Import does not execute the plugin.

New packages and bare-manifest references start disabled; use Toggle to enable
them, then Use or Save. Updates preserve the existing activation choice, unless
a command conflict requires disabling the plugin. Duplicate bare-manifest IDs
are refused; import a complete package when updating. Bundled plugins are
updated through the Beam68 installer. Directory packages containing links or
exceeding the bounded review limits are refused. Review is not authentication
of the author or a security boundary around native code.

## Restoring plugin settings defaults

Restore defaults fills the open plugin dialog from the manifest's declared
defaults. It does not write settings or notify the running launcher. Save validates
and commits those values; Cancel, Escape or closing the window discards pending
changes. Restore defaults preserves unknown file keys when eventually saved.
A plugin's Save is independent: cancelling the main Preferences window later
does not undo settings already saved in the plugin dialog.

### AmiHASS

The optional AmiHASS plugin starts disabled. Enable it after configuring and
starting AmiHASS. `ha:status` checks connection status; `ha:kitchen` searches
entities. Select an entity for its state and supported actions. Every action
requires confirmation. Connection credentials remain in AmiHASS; Beam68 has
no separate network configuration for this plugin.

### Plugin search history and favorites

Use F7/Shift+F7 in a plugin query to recall that plugin's read-only history.
The application history stays separate, including when older mixed history
files are present. Histories are bounded to 12 entries per plugin and are read
on demand. Unknown or action entries in edited plugin-history files are ignored.

F6 pins or unpins a read-only query or entity result. Saved query favorites use
`QUERY:<query>` records in the usual Favorites.txt and retain favorite groups.
Opening them only fills the query field. Download, playback, device-control and
macro-execution commands cannot be pinned. F6 updates temporary, active and
saved Favorites copies so old Use settings cannot override the new choice.

## Result rows in 0.5

Appearance → Window layout includes Two-line rows, enabled by default. The
launcher shows the name above its containing drawer or available description.
Disable it for compact columns. Compact mode and short windows use single-line
rows automatically. Use applies this preference to the running launcher; Save
also keeps it for subsequent sessions.

The launcher category buttons select existing scopes; they do not change what
is indexed. Tab or right-click opens applicable actions for indexed results.
The footer shows the default Enter action; Escape closes just the action menu.

## Plugin readiness and clipboard limits

Select a plugin to see its readiness in the Preferences title, then open Details
for the full status. Checks cover TCP/IP, the configured Wikipedia downloader,
AmiHASS/DOpus/ARexx/player service ports and WHDLoad's executable where applicable.
A Ready result describes these dependencies; it does not enable the plugin or
promise that an external server/player will succeed. Wikipedia/Aminet are not
contacted by these local checks. AmiHASS Test connection explicitly requests
read-only service status and distinguishes a connected server from missing
configuration. It does not start services or operate devices.

Clipboard Tools has entry-count, retained-text budget and expiry settings.
Recording remains off until explicitly started with `clip:history on`. Restart
recording after changing its limits. Disabling the plugin or quitting Beam68
stops it; stopping/clearing removes its temporary RAM: history. Other files saved
by the user and current clipboard contents are retained.

Plugin settings fit the current screen using pages when needed. Page changes
retain pending values; Save commits the entire settings file, Cancel discards
all pending values, and Restore defaults stages defaults across all pages.
Priority up/down are disabled at their respective boundaries; Settings requires
a plugin that declares settings and Remove remains disabled for bundled plugins.

Known path settings offer Browse: Wikipedia curl/OpenURL and WHDLoad select
executables; Music Library and Aminet download settings select drawers. The
requester fills the current pending field only. Save commits it; Cancel
preserves the previous settings. Paths longer than the setting's 63-character
limit are rejected visibly rather than silently shortened. Full command
expressions remain text fields. Dependency details include the configured path
or service name without running it or contacting remote services.

## Finding settings and drawer rules

Use Find settings in the sidebar or Ctrl+F. Words match setting names and
keywords; plugin names are included. Open jumps to the relevant page and focuses
the control, preserving pending main-window edits. Selecting a plugin this way
does not enable it.

In Indexing, select a directory and open Drawer rules. Depth can inherit, use a
limit from 0 to 16, or be unlimited. An empty file-pattern override inherits the
global patterns. Apply stages the rule; Cancel discards changes to that dialog.
Main Use or Save commits the pending configuration. Rules follow the exact root
path when directories are reordered. Shared scans and plugins using shared roots
honour these rules; a plugin's explicitly separate root uses global rules.

## Named searches and result details

Ctrl+S or Save search in the launcher asks for a name for a local query. Saved
searches appear in the Searches favorites group; opening one fills the query
field and leaves the launcher open. Duplicate names and commands that could
perform actions are rejected. Remove them through Favorites like other entries.

Details in the result action menu opens a separate read-only window with full
path, available file size/date, match reason and ranking context. Unavailable
files can still show their remembered path. Up/Down scroll; Escape closes it.

Aminet resumes only after an explicit choice and validation of the partial file,
server range and strong ETag. Keep partial allows a later explicit retry from the
same download drawer; changing the query or reopening Beam68 never resumes it
silently. Closing the transfer window cancels and removes its partial data.

## Editing a saved search

Select a named search in Favorites, then Edit search. Change its name and local
query and choose Apply. The group and row order are retained. Duplicate names
and action queries are rejected. Cancel leaves the prior pending entry intact.
Main Use/Save commits Favorites changes through the existing favorites workflow;
closing the main window with Cancel discards unapplied edits.

## Local text preview

The action menu offers Text preview for `.txt`, `.readme`, `.guide` and README
files. It reads at most 4 KB, strips Guide directives without executing them,
and rejects binary control characters. The separate window scrolls with Up/Down
and closes with Escape. It is omitted on screens at most 225 lines tall.
Unavailable files report a read failure without opening a missing-volume prompt.

## Retained Aminet transfers

`aminet:partials` lists retained slots in the configured download drawer.
Their byte counts come from bounded metadata; bytes are checked again before
resuming. Open an entry to see its package and location. Resume uses that slot
and asks before downloading; Discard asks first and preserves completed archives.
Discard is refused while another Aminet download is active. A damaged or changed
partial cannot be appended. Verification has progress and cancellation before a
network connection is opened. Listing and inspecting partials uses local files.

## Search responsiveness

Indexed matching uses cancellable 32-item/20 ms slices. Only a completed ranking
is published, so a partly checked candidate set cannot become an Enter target.
Typing, hiding the window or changing the index invalidates unfinished work.
The budget is checked between items; filesystem calls and an individual match
are not forcibly interrupted. Scan timing is checked before each next entry.

For the corrected 0.7 startup refresh, an identical cached snapshot does not
rewrite files in a watched drawer. Background ranking for the same query keeps
the previous complete list visible. The selection guard is evaluated against
completed results, and stale rows are not associated with new query text.

## Optional AmiNotis notifications

Enable **AmiNotis notifications** in the Notifications section of Preferences
(or set `AMINOTIS=YES`). Use applies it to the running launcher; Save also
retains the choice for later sessions. In the corrected 0.7 installer,
fresh settings enable delivery when the local AmiNotis service is already
running, and disable it otherwise. Retained settings and explicit on/off values
are preserved on updates and reinstalls. Detection happens during installation,
not on every launch, so disabling delivery stays effective.

With the independent AmiNotis protocol-v2 service already running, Beam68
sends download completion/failure notifications and the results of explicit
indexing requests (F2, scan:start, retrying a failed root, or REINDEX). An
unreadable, truncated or full scan is reported as incomplete. Startup scans,
automatic drawer refreshes and cancelled operations remain quiet. Indexing
notifications describe the main index walk; separate plugin index jobs keep
their own status. Aminet Browser must be enabled separately.

Delivery is local and asynchronous. Beam68 neither starts nor bundles the
AmiNotis service, makes no network request to notify, and does not wait for a
popup. Missing/busy services, queue overflow and delivery timeouts can drop
notifications; there is no replay. AmiNotis controls presentation, rules and
Do Not Disturb. Events can include package names and local paths.

## Search-line and browser behavior in 0.8

Result row spacing controls the list; it cannot shrink the search line below
its full font height, caret and lower padding. Compact mode follows the same rule.
Wikipedia requests OpenURL's new-window command for full articles. Map that
command to a new tab in the selected browser's OpenURL profile, with the correct
ARexx port. See the Wikipedia plugin README for an Amelinium profile example.

The prompt width is measured with the selected font and shortens on narrow
windows so long queries can scroll without overlapping it. Wikipedia's separate
summary window has loading feedback, Cancel and Retry; Open article displays the
OpenURL command result and guards against repeated pending requests. Its excerpt
and attribution wrap and scroll on a 320x200 display.

Native NetSurf, IBrowse, Amelinium and Tachyon use explicit new-tab requests in
running browsers selected by the OpenURL profiles. Browser replies are checked;
rejection or timeout does not launch another instance. See
[BROWSER_HANDOFF.md](BROWSER_HANDOFF.md) for ports, setup and compatibility limits.

Wikipedia's article language and UI language are separate: its menus and errors
follow the system catalog. Copy > Summary preserves the displayed attribution;
Copy > Article link copies only the URL. Standard OpenURL bookmark templates
reuse the same browser profiles as Wikipedia. Custom templates are preserved.
