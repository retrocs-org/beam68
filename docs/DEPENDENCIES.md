# Optional dependencies

The base launcher works offline. Enable optional integrations in Preferences.

| Tool or integration | Needed | Fresh install |
| --- | --- | --- |
| Calculator, Clock, Memory, File Finder, System Commands, Assigns and Volumes | Included; no external application | Enabled |
| Clipboard Tools, Date Utilities, Task Manager, Workbench Windows, Developer Tools | Included; clipboard recording requires explicit opt-in | Disabled |
| Wikipedia | TCP/IP and a configured curl executable with verified HTTPS support; OpenURL for full articles | Disabled |
| Aminet Browser | TCP/IP; an archive handler for opening packages; MultiView for readmes; V44+ for Open drawer and Install actions | Disabled |
| Music Library | Music files and a configured player command; blank music drawer uses the main indexing roots | Disabled |
| Music Controls | A supported running player and its ARexx interface | Disabled |
| WHDLoad | WHDLoad and installed game files; some games need their own support files | Disabled |
| DOpus | Directory Opus with the configured ARexx port | Disabled |
| ARexx Runner | RexxMast and configured macro/script paths | Disabled |
| AmiHASS | A running, configured AmiHASS service connected to Home Assistant | Disabled |
| AmiNotis notifications | A running local AmiNotis service; its popup rules still apply | Detected on fresh installation; explicit choices are preserved |

Plugin **Details** shows local readiness; **Settings** configures the integration.
A Ready status does not establish that an external server or application will
complete a request. Notifications are an integration, not a bundled plugin.

See [Wikipedia settings](../Plugins/Wikipedia/README.md),
[browser profiles and compatibility](BROWSER_HANDOFF.md),
[Aminet Browser](AMINET_BROWSER.md), and [Preferences](PREFERENCES.md).
Standard OpenURL bookmark commands reuse supported running browsers; custom URL
commands retain their configured behavior. AmigaOS plugin-archive import needs
C:LhA or C:UnZip, or an already unpacked plugin drawer.
