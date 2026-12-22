# Beam68

A keyboard-driven launcher for classic AmigaOS. Press your hotkey, find an
application, file or drawer, and press Enter.

[Website](https://beam68.retrocs.org/) ·
[Downloads](https://beam68.retrocs.org/get.php) ·
[Help](https://beam68.retrocs.org/help.php) ·
[Changelog](CHANGELOG.md)

**0.8 is in development.** Published packages are on the download page.

## Features

- Fast local search with categories, favorites, aliases and search history.
- Background indexing of your chosen drawers, with depth and exclusion controls.
- 19 bundled plugins, including Calculator, Aminet, Wikipedia, music, WHDLoad
  and AmiHASS.
- Native Preferences, editable themes and English, German and Swedish interfaces.

## Get started

1. Unpack the LHA and double-click **Install**. Choose **Novice** for standard setup.
2. Press **Ctrl+Alt+Space**, or your configured shortcut, to open Beam68.
3. Press **F5** for Preferences and choose your drawers under **Indexing**.
4. Type a name, select a result and press **Enter**. **Escape** hides the launcher;
   **F1** opens command help. Try `prefs:` or `=12*(3+4)`.

**Use** applies settings for the session; **Save** keeps them. Updates preserve
saved choices. Six essential local plugins start enabled; network and other
optional plugins start disabled. Enable them under **Plugins** when needed.

## Requirements

AmigaOS 3.0+, a 68000+ CPU and no FPU. The graphical installer needs the AmigaOS
Installer utility. Memory use depends on your index and enabled plugins;
[optional integrations](docs/DEPENDENCIES.md) have additional requirements.

## Documentation

- [Full manual](Beam68.guide) and [setup & troubleshooting](https://beam68.retrocs.org/help.php)
- [Preferences](docs/PREFERENCES.md) and [browser compatibility](docs/BROWSER_HANDOFF.md)
- [Build & contribute](DEVELOPMENT.md), [plugin SDK](sdk/README.md) and [translations](TRANSLATING.md)

[MIT License](LICENSE)
