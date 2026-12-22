<?php
declare(strict_types=1);
define('BEAM68_PAGE', true);
require __DIR__ . '/includes/site.php';
require __DIR__ . '/includes/faq.php';
page_start('Beam68 — Help.', 'First-run setup, plugin requirements and troubleshooting for Beam68 on classic AmigaOS.', 'help');
?>
<section class="page-intro wrap"><p class="eyebrow">HELP</p><h1>Get going.<br>Find an answer.</h1><p>Setup and everyday use, with checks for common problems. This help follows the source tree; consult your installed AmigaGuide and the published package's release notes for that version.</p></section>
<section class="wrap docs-layout">
<nav class="docs-nav" aria-label="Help topics"><a href="#first-run">First run</a><a href="#troubleshooting">Troubleshooting</a><a href="#dependencies">Dependencies</a><a href="#setup">Settings &amp; updates</a><a href="#search">Searching</a><a href="#plugins">Plugins &amp; themes</a><a href="#integrations">Integrations</a></nav>
<div class="status-content">
<article id="first-run"><h2>Your first search</h2><div class="help-copy"><ol>
<li>Unpack the LHA and double-click <strong>Install</strong>. Novice handles the standard setup and starts Beam68 in the background.</li>
<li>Press your configured shortcut, <strong>Ctrl+Alt+Space</strong> by default. Press <strong>F5</strong> for Preferences, or open SYS:Prefs/Beam68Prefs.</li>
<li>On Indexing, add a drawer containing your applications. Check depth, item types and exclusions. <strong>Use</strong> applies the session's choices; <strong>Save</strong> also keeps them after a restart.</li>
<li>Let the background scan finish. Type an application's name, select a result and press Enter. Try <code>prefs:</code> or <code>=12*(3+4)</code>. Escape hides the window; F1 opens command help.</li>
<li>On Plugins, enable only the optional tools you want and check their Settings. Six essential local plugins start enabled; network plugins start disabled. Apply the main Preferences with Use or Save.</li>
</ol><p>Plugin settings have their own Save and Cancel window. A retained hotkey can differ from the default: the installer's final message shows the configured keys.</p></div></article>
<article id="troubleshooting"><h2>Troubleshooting</h2><div class="help-copy"><dl>
<dt>The hotkey does nothing</dt><dd>Check that Beam68 is running in Exchange and that the keys match saved settings. Start it if needed, or check General for conflicts. Escape hides the launcher; F4 quits it.</dd>
<dt>No application results</dt><dd>Check category/prefix, indexed drawers, depth, item types and exclusions. Select All or clear the prefix, correct Indexing, then press F2 to rescan. Shift+F2 rebuilds from scratch.</dd>
<dt>A result is unavailable</dt><dd>Check the volume and target. Reconnect and press F2. An icon-only Workbench project needs its .info and configured default tool; an executable itself may still be missing.</dd>
<dt>A plugin prefix is disabled or unavailable</dt><dd>Check activation, Details/readiness and Settings in Plugins. Enable the plugin, install or start its dependency, then apply Use or Save.</dd>
<dt>Wikipedia cannot connect</dt><dd>Follow the reported DNS, connection, timeout, HTTPS or certificate error. Check the network and curl path. For certificate errors check the clock and CA certificates; keep verification enabled, then Retry.</dd>
<dt>A link opens another browser instance</dt><dd>Check the enabled OpenURL profile and supported ARexx port. Some browser builds lack a reusable interface; see the browser notes below.</dd>
<dt>Settings disappear after restarting</dt><dd>Use is temporary; Save retains changes. Individual plugin settings have their own Save and Cancel controls.</dd>
<dt>An Aminet archive opens but is not installed</dt><dd>Beam68 opens the archive with your handler. Follow that package's own installer; Beam68 does not automatically install the contents.</dd>
<dt>No notification appears</dt><dd>Check Notifications settings, the running AmiNotis service and its popup rules. Downloads and manually started indexing can report results. Automatic scans and cancellations stay quiet.</dd>
</dl><p>For a problem report, include the app/running versions from Preferences About..., your OS, the exact message and the steps.</p></div></article>
<article id="dependencies"><h2>Before enabling a plugin</h2><div class="help-copy"><p>The base launcher works offline. Wikipedia needs TCP/IP and curl with verified HTTPS; OpenURL is needed only for full articles. Aminet needs TCP/IP and handlers for its completion actions. Music, WHDLoad, DOpus, ARexx and AmiHASS need their corresponding applications or services.</p><p>See the <a href="https://github.com/retrocs-org/beam68/blob/main/README.md#optional-dependencies">dependency table ↗</a> and <a href="https://github.com/retrocs-org/beam68/blob/main/docs/BROWSER_HANDOFF.md">browser setup and compatibility ↗</a>. Local readiness checks do not prove that an external server will succeed.</p></div></article>
<?php foreach (['setup' => 'Settings & updates', 'search' => 'Searching', 'plugins' => 'Plugins & themes', 'integrations' => 'Integrations'] as $group => $title): ?>
<article id="<?= escape($group) ?>"><h2><?= escape($title) ?></h2><div class="faq-list help-faqs"><?php foreach (help_questions() as $item): if ($item['group'] === $group) help_question($item); endforeach; ?></div></article>
<?php endforeach; ?>
</div></section>
<?php page_end(); ?>
