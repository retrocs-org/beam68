/* Automated real Installer lifecycle. Only test-installer.py may launch this
 * destructive test inside the disposable AmigaMac profile. No desktop use. */
#include "beam.h"
#include "control.h"
#include "installer_driver.h"
#include "stack_guard.h"
#include "../../src/aminotis_sdk/aminotis_wire.h"
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <exec/memory.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>
#define APP "SYS:Utilities/Beam68/Beam68"
#define CTL "Builds:New/Beam68/Beam68Ctl"
static FILE *proof;
static struct BeamConfig cfg;
static const char *paths[] = {BEAM_CONFIG_ENVARC,
                              BEAM_CONFIG_SESSION,
                              "SYS:Utilities/Beam68/Aliases.txt",
                              "SYS:Utilities/Beam68/Snippets.txt",
                              "SYS:Utilities/Beam68/themes/Upgrade.theme",
                              "ENVARC:Beam68/Plugins/Clock.cfg"};
static unsigned long hashes[6];
static int driver_level, driver_cancel, driver_destination, driver_autostart = 1;
static LONG run(const char *command)
{
    return SystemTags((STRPTR)command, NP_StackSize, 65536UL, TAG_DONE);
}
static int check(int ok, const char *text)
{
    fprintf(proof, "%s: %s\n", ok ? "PASS" : "FAIL", text);
    fflush(proof);
    return ok;
}
static int exists(const char *path)
{
    struct Process *process=(struct Process *)FindTask(NULL);APTR previous=process->pr_WindowPtr;
    BPTR lock;process->pr_WindowPtr=(APTR)-1;lock=Lock((STRPTR)path,ACCESS_READ);process->pr_WindowPtr=previous;
    if(lock)UnLock(lock);
    return lock!=0;
}
static void directory(const char *path)
{
    BPTR lock = CreateDir((STRPTR)path);
    if (lock)
        UnLock(lock);
}
static int text(const char *path, const char *value)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return 0;
    fputs(value, f);
    return fclose(f) == 0;
}
static int hash(const char *path, unsigned long *out)
{
    FILE *f = fopen(path, "rb");
    int ch;
    if (!f)
        return 0;
    *out = 2166136261UL;
    while ((ch = fgetc(f)) != EOF)
        *out = (*out ^ (unsigned char)ch) * 16777619UL;
    return fclose(f) == 0;
}
static int version(const char *expected)
{
    char result[32];
    int attempt, status = -1;
    /* A freshly restarted old release can be busy scanning for longer than
       the control query's half-second timeout. Retry only an absent reply;
       a reply naming the wrong release fails immediately. */
    for (attempt = 0; attempt < 10; attempt++)
    {
        status = beam_control_version(result, sizeof(result));
        if (status == 1)
        {
            fprintf(proof, "VERSION: expected=%s actual=%s attempt=%d\n", expected, result,
                    attempt + 1);
            fflush(proof);
            return !strcmp(result, expected);
        }
        if (status == 0)
            break;
        Delay(1);
    }
    fprintf(proof, "VERSION: expected=%s no reply status=%d\n", expected, status);
    fflush(proof);
    return 0;
}
static int driver_ready(void)
{
    struct MsgPort *p;
    Forbid();
    p = FindPort(QA_DRIVER_PORT);
    Permit();
    return p != NULL;
}
static int driver_command(int action, const char *title)
{
    struct InstallerCommand *m = AllocVec(sizeof(*m), MEMF_PUBLIC | MEMF_CLEAR);
    struct MsgPort *reply = CreateMsgPort(), *p;
    int i, ok = 0;
    if (!m || !reply)
    {
        if (m)
            FreeVec(m);
        if (reply)
            DeleteMsgPort(reply);
        return 0;
    }
    m->message.mn_Length = sizeof(*m);
    m->message.mn_ReplyPort = reply;
    m->action = action;
    m->level = driver_level;
    m->cancel = driver_cancel;
    m->destination = driver_destination;
    m->autostart = driver_autostart;
    if (title)
        beam_copy(m->title, title, sizeof(m->title));
    Forbid();
    p = FindPort(QA_DRIVER_PORT);
    if (p)
        PutMsg(p, (struct Message *)m);
    Permit();
    if (p)
    {
        for (i = 0; i < 500; i++)
        {
            if (GetMsg(reply))
            {
                ok = m->result;
                break;
            }
            Delay(1);
        }
        if (i == 500)
            return 0;
    }
    FreeVec(m);
    DeleteMsgPort(reply);
    return ok;
}
static int install(const char *package, const char *label, int mode)
{
    char command[512];
    BPTR lock, old;
    LONG code;
    fprintf(proof, "STAGE: %s\n", label);
    fflush(proof);
    lock = Lock((STRPTR)package, ACCESS_READ);
    if (!lock)
        return 0;
    old = CurrentDir(lock);
    sprintf(command,
            "SYS:System/Installer %s/Install APPNAME Beam68 MINUSER NOVICE DEFUSER NOVICE LOGFILE "
            "AutoRun:upgrade-installer.log",
            package);
    if (!driver_command(mode, !strcmp(package, "Builds:Old/Beam68") ? "Builds:Old/Beam68/Install"
                                                                    : "Builds:New/Beam68/Install"))
    {
        CurrentDir(old);
        UnLock(lock);
        return 0;
    }
    code = run(command);
    if (!driver_command(QA_DISARM, NULL))
        code = 20;
    CurrentDir(old);
    UnLock(lock);
    return code == 0;
}
static int settings(void)
{
    int loaded;
    beam_config_defaults(&cfg);
    loaded = beam_config_read_active(&cfg);
    fprintf(proof,
            "CONFIG: loaded=%d width=%d depth=%d theme=%d edited=%d color=%lx hotkey=%s clock=%d "
            "music=%d aminet=%d\n",
            loaded, cfg.window_width, cfg.max_depth, cfg.theme,
            cfg.theme_modified[BEAM_THEME_LATTE], cfg.theme_colors[BEAM_THEME_LATTE][0], cfg.hotkey,
            beam_plugin_enabled(&cfg, "PROGDIR:Plugins/Clock/Clock.plugin"),
            beam_plugin_enabled(&cfg, "PROGDIR:Plugins/MusicLibrary/MusicLibrary.plugin"),
            beam_plugin_enabled(&cfg, "PROGDIR:Plugins/AminetBrowser/AminetBrowser.plugin"));
    fflush(proof);
    return loaded && cfg.window_width == 610 && cfg.max_depth == 2 &&
           cfg.theme == BEAM_THEME_LATTE && cfg.theme_modified[BEAM_THEME_LATTE] &&
           cfg.theme_colors[BEAM_THEME_LATTE][0] == 0x112233UL &&
           !strcmp(cfg.hotkey, "rawkey control alt space") &&
           !beam_plugin_enabled(&cfg, "PROGDIR:Plugins/Clock/Clock.plugin") &&
           beam_plugin_enabled(&cfg, "PROGDIR:Plugins/MusicLibrary/MusicLibrary.plugin") &&
           !beam_plugin_enabled(&cfg, "PROGDIR:Plugins/AminetBrowser/AminetBrowser.plugin");
}

static struct MsgPort *notification_fixture;
static int start_notification_fixture(void)
{
    struct MsgPort *existing;
    Forbid();existing=FindPort((STRPTR)AN_PORT);Permit();
    if(existing)return 0;
    notification_fixture=CreateMsgPort();if(!notification_fixture)return 0;
    notification_fixture->mp_Node.ln_Name=(STRPTR)AN_PORT;
    Forbid();AddPort(notification_fixture);Permit();return 1;
}
static void stop_notification_fixture(void)
{
    struct Message *message;
    if(!notification_fixture)return;
    Forbid();RemPort(notification_fixture);
    while((message=GetMsg(notification_fixture))) {
        struct ANMessage *request=(struct ANMessage *)message;
        if(message->mn_Length==sizeof(*request) && request->magic==AN_MAGIC && request->version==AN_VERSION) {
            request->phase=AN_REPLIED;request->response.result=AN_UNAVAILABLE;
        }
        if(message->mn_ReplyPort)ReplyMsg(message);
    }
    Permit();DeleteMsgPort(notification_fixture);notification_fixture=NULL;
}
static int disable_notifications(void)
{
    char response[160];
    beam_config_defaults(&cfg);
    if(!beam_config_read_active(&cfg))return 0;
    cfg.aminotis=0;
    return beam_config_write(&cfg,BEAM_CONFIG_ENVARC) &&
        beam_config_write(&cfg,BEAM_CONFIG_SESSION) && beam_control_reload(response,sizeof(response))>0;
}
static int notifications_enabled(int expected)
{
    beam_config_defaults(&cfg);
    return beam_config_read_active(&cfg) && cfg.aminotis==expected;
}

static int shell_update_qa(const char *expected)
{
    BPTR package=Lock((STRPTR)"Builds:New/Beam68",ACCESS_READ),old;
    unsigned long installed,source,guide;int ok=0;LONG result;
    if(!package)return 0;
    old=CurrentDir(package);
    if(!check(start_notification_fixture(),"Start private service-presence fixture for Shell installation"))goto done;
    if(!check(run("Execute >AutoRun:shell-installer-proof.txt scripts/Install-Beam68")==0 && version(expected),"Shell fresh install starts the packaged version"))goto done;
    if(!check(hash(APP,&installed) && hash("Builds:New/Beam68/Beam68",&source) && installed==source,"Shell install program bytes match the candidate"))goto done;
    if(!check(notifications_enabled(1),"Fresh Shell installation detects the running notification service"))goto done;
    if(!check(disable_notifications(),"User can apply and save notification off with the service running"))goto done;
    if(!check(run("Execute >>AutoRun:shell-installer-proof.txt scripts/Install-Beam68")==0 && version(expected) && !exists("SYS:Utilities/Beam68/.Beam68Update"),"Shell update stages and commits before normal operation"))goto done;
    if(!check(notifications_enabled(0),"Shell update preserves explicit notification off despite service presence"))goto done;
    if(!check(text("SYS:Utilities/Beam68/Beam68.guide","Private rollback sentinel\n") && hash("SYS:Utilities/Beam68/Beam68.guide",&guide),"Seed a changed installed guide before a failed Shell update"))goto done;
    if(!Rename((STRPTR)"Plugins/AminetBrowser/AminetBrowser.guide",(STRPTR)"Plugins/AminetBrowser/AminetBrowser.guide.qa-off"))goto done;
    result=run("Execute >>AutoRun:shell-installer-proof.txt scripts/Install-Beam68");
    if(!Rename((STRPTR)"Plugins/AminetBrowser/AminetBrowser.guide.qa-off",(STRPTR)"Plugins/AminetBrowser/AminetBrowser.guide"))goto done;
    if(!check(result!=0 && hash("SYS:Utilities/Beam68/Beam68.guide",&installed) && installed==guide &&
         !exists("SYS:Utilities/Beam68/.Beam68Update"),"A real Shell copy failure restores files replaced earlier in the update"))goto done;
    if(!check(run("Run >NIL: " APP)==0 && run(CTL " WAITREADY")==0 && version(expected),"Recovered Shell installation starts normally"))goto done;
    ok=1;
done:
    stop_notification_fixture();CurrentDir(old);UnLock(package);return ok;
}

static int advanced_qa(const char *expected)
{
    if(!check(run("Builds:UpdateJournalQA DISPOSABLE-QA >AutoRun:update-journal-proof.txt")==0,"Native update journal interruption and conflict recovery"))return 0;
    unsigned long installed, source;
    struct MsgPort *disk;
    int level, code;
    if (exists(APP) &&
        !install("Builds:New/Beam68", "Clear before extended tests", QA_UNINSTALL_REMOVE))
        return 0;
    driver_cancel = 1;
    install("Builds:New/Beam68", "Cancel welcome before any file operations", QA_INSTALL);
    driver_cancel = 0;
    if (!check(!exists(APP) && !exists("SYS:Prefs/Beam68Prefs") && !exists("Beam68QASmall:Beam68") && !exists(BEAM_CONFIG_ENVARC) && !beam_control_running(),
               "Cancel leaves no installed program, settings or resident"))
        return 0;
    code = run(CTL " CHECKINSTALL RAM:Beam68MissingDestination");
    if (!check(code != 0 && !exists("RAM:Beam68MissingDestination"),
               "Unavailable destination rejected without creating it"))
        return 0;
    if (exists("Beam68QASmall:"))
        return 0;
    if(!check(run("C:Mount Beam68QASmall: FROM Builds:QASmall.mount")==0,"Mount a private small recoverable RAM filesystem"))return 0;
    if(!check(Inhibit("Beam68QASmall:",DOSTRUE),"Inhibit only the private RAM filesystem before format"))return 0;
    code=Format("Beam68QASmall:","Beam68QASmall",ID_FFS_DISK);
    Inhibit("Beam68QASmall:",DOSFALSE);
    if(!check(code,"Format and activate the private small RAM filesystem"))return 0;
    disk = DeviceProc("Beam68QASmall:");
    if (!disk)
        return 0;
    if (!check(run(CTL " CHECKINSTALL Beam68QASmall:") != 0,
               "Insufficient disk space rejected by real package preflight"))
        return 0;
    if (!check(DoPkt2(disk, ACTION_WRITE_PROTECT, DOSTRUE, 0) != 0,
               "Write protect only the disposable RAM destination"))
        return 0;
    if (!check(run(CTL " CHECKINSTALL Beam68QASmall:") != 0,
               "Write-protected destination rejected before installation"))
        return 0;
    driver_level = 1;
    driver_destination = 1;
    install("Builds:New/Beam68", "Intermediate install into write-protected destination",
            QA_INSTALL);
    if (!check(!exists(APP) && !exists("SYS:Prefs/Beam68Prefs") && !exists("Beam68QASmall:Beam68") && !exists(BEAM_CONFIG_ENVARC) && !beam_control_running(),
               "Rejected destination does not replace files, settings or start a resident"))
        return 0;
    if (!DoPkt2(disk, ACTION_WRITE_PROTECT, DOSFALSE, 0))
        return 0;
    install("Builds:New/Beam68", "Intermediate install into undersized destination", QA_INSTALL);
    if (!check(!exists(APP) && !exists("SYS:Prefs/Beam68Prefs") && !exists("Beam68QASmall:Beam68") && !exists(BEAM_CONFIG_ENVARC) && !beam_control_running(),
               "Disk-full preflight stops the real Installer before copying"))
        return 0;
    driver_destination = 0;
    for (level = 1; level <= 2; level++)
    {
        driver_level = level;
        driver_autostart = level == 1;
        if (!check(install("Builds:New/Beam68",
                           level == 1 ? "Intermediate fresh installation"
                                      : "Expert fresh installation",
                           QA_INSTALL) &&
                       version(expected),
                   "Advanced Installer starts the expected resident"))
            return 0;
        if (!check(hash(APP, &installed) && hash("Builds:New/Beam68/Beam68", &source) &&
                       installed == source,
                   "Installed program bytes match the current package"))
            return 0;
        if (!check(exists("SYS:WBStartup/Beam68Start") == driver_autostart,
                   "Advanced autostart choice is honored"))
            return 0;
        if(!check(notifications_enabled(0),"Fresh advanced installation leaves notifications off without the service"))return 0;
        driver_level = 0;
        driver_autostart = 1;
        if (!check(install("Builds:New/Beam68", "Remove advanced test installation",
                           QA_UNINSTALL_REMOVE) &&
                       !exists(APP) && !beam_control_running(),
                   "Advanced test installation removes cleanly"))
            return 0;
    }
    if(!shell_update_qa(expected))return 0;
    driver_level=0;
    if(!check(install("Builds:New/Beam68","Remove Shell test installation",QA_UNINSTALL_REMOVE) && !exists(APP) && !beam_control_running(),"Shell test installation removes cleanly"))return 0;
    return 1;
}

static int qa(int argc, char **argv)
{
    int i, ok = 0;
    unsigned long after;
    {
        char token[80], startup[8192];
        FILE *guard;
        size_t n;
        if (argc != 5 || strcmp(argv[1], "DISPOSABLE-QA"))
            return 20;
        guard = fopen("Builds:qa-token.txt", "r");
        if (!guard)
            return 20;
        if (!fgets(token, sizeof(token), guard))
        {
            fclose(guard);
            return 20;
        }
        fclose(guard);
        token[strcspn(token, "\r\n")] = 0;
        if (strlen(token) != 32 || strcmp(token, argv[4]))
            return 20;
        guard = fopen("AutoRun:Startup", "r");
        if (!guard)
            return 20;
        n = fread(startup, 1, sizeof(startup) - 1, guard);
        fclose(guard);
        startup[n] = 0;
        if (!strstr(startup, token) || !strstr(startup, "Builds:InstallerLifecycleQA"))
            return 20;
    }
    proof = fopen("AutoRun:upgrade-proof.txt", "w");
    if (!proof)
        return 20;
    if (run("Run >NIL: Builds:InstallerDriver DISPOSABLE-QA"))
        goto finish;
    for (i = 0; i < 100 && !driver_ready(); i++)
        Delay(1);
    if (!check(driver_ready(), "Native Installer automation driver ready"))
        goto finish;
    fprintf(proof, "CLEAN START: app=%d resident=%d\n", exists(APP), beam_control_running());
    fflush(proof);
    if (!check(!exists(APP) && !beam_control_running(),
               "Fresh disposable guest, no installed Beam68"))
        goto finish;
    if (exists("Builds:extended-only-qa"))
    {
        if (!advanced_qa(argv[3]))
            goto finish;
        fputs("PASS: automated extended Installer matrix completed.\n", proof);
        ok = 1;
        goto finish;
    }
    if (!check(install("Builds:Old/Beam68", "Install previous package with Novice", QA_INSTALL) &&
                   version(argv[2]),
               "Previous packaged installer starts expected resident version"))
        goto finish;
    if (run(CTL " QUITWAIT"))
        goto finish;
    beam_config_defaults(&cfg);
    if (!beam_config_read_active(&cfg))
        goto finish;
    cfg.theme = BEAM_THEME_LATTE;
    cfg.theme_modified[BEAM_THEME_LATTE] = 1;
    cfg.theme_colors[BEAM_THEME_LATTE][0] = 0x112233UL;
    cfg.window_width = 620;
    cfg.max_depth = 3;
    beam_plugin_set_enabled(&cfg, "PROGDIR:Plugins/Clock/Clock.plugin", 0);
    beam_plugin_set_enabled(&cfg, "PROGDIR:Plugins/MusicLibrary/MusicLibrary.plugin", 1);
    if (!beam_config_write(&cfg, BEAM_CONFIG_ENVARC))
        goto finish;
    cfg.window_width = 610;
    cfg.max_depth = 2;
    if (!beam_config_write(&cfg, BEAM_CONFIG_SESSION))
        goto finish;
    directory("SYS:Utilities/Beam68/themes");
    directory("ENVARC:Beam68/Plugins");
    if (!text(paths[2], "# Preserve user aliases\nupgradeqa=SYS:Tools/Clock\n") ||
        !text(paths[3], "upgradeqa=User snippet\n") ||
        !text(paths[4], "BEAM68THEME=1\nCOLORS=112233,445566,778899,AABBCC,102030\n") ||
        !text(paths[5], "SHOW_SECONDS=YES\n"))
        goto finish;
    if (run("Run >NIL: " APP) || run(CTL " WAITREADY"))
        goto finish;
    if (!check(
            version(argv[2]) && settings(),
            "Seeded saved/session overrides, palette and plugin choices work on previous version"))
        goto finish;
    for (i = 0; i < 6; i++)
        if (!hash(paths[i], &hashes[i]))
            goto finish;
    if (!check(install("Builds:New/Beam68", "Novice update to current package", QA_INSTALL) &&
                   version(argv[3]),
               "Actual update stops old resident and starts expected current version"))
        goto finish;
    {
        unsigned long installed, source;
        if (!check(hash(APP, &installed) && hash("Builds:New/Beam68/Beam68", &source) &&
                       installed == source, "Updated program bytes match the current package"))
            goto finish;
    }
    for (i = 0; i < 6; i++)
        if (!check(hash(paths[i], &after) && after == hashes[i], paths[i]))
            goto finish;
    if (!check(settings(),
               "Active overrides, custom palette, plugin choices and Ctrl+Alt+Space preserved"))
        goto finish;
    if (!check(install("Builds:New/Beam68", "Uninstall with Keep settings", QA_UNINSTALL_KEEP),
               "Keep-settings Installer completed"))
        goto finish;
    if (!check(!exists(APP) && !beam_control_running() && !exists("SYS:Prefs/Beam68Prefs") &&
                   !exists("SYS:WBStartup/Beam68Start"),
               "Uninstall removes app, Preferences, startup and resident"))
        goto finish;
    if (!check(hash(paths[0], &after) && after == hashes[0] && hash(paths[1], &after) &&
                   after == hashes[1] && hash(paths[5], &after) && after == hashes[5],
               "Keep settings retains saved, temporary and plugin configuration"))
        goto finish;
    if (!check(install("Builds:New/Beam68", "Reinstall with kept settings", QA_INSTALL) &&
                   version(argv[3]) && settings(),
               "Reinstall retains kept settings"))
        goto finish;
    directory("ENVARC:Beam68/PluginQueries");
    if (!text("ENVARC:Beam68/PluginQueries/qa.cache", "Disposable cached query") ||
        !text(BEAM_CONFIG_SESSION ".bak", "Temporary backup") ||
        !text(BEAM_CONFIG_SESSION ".new", "Pending session settings"))
        goto finish;
    if (!check(install("Builds:New/Beam68", "Uninstall with Remove settings", QA_UNINSTALL_REMOVE),
               "Remove-settings Installer completed"))
        goto finish;
    {
        static const char *removed[] = {APP,
                                        "SYS:Prefs/Beam68Prefs",
                                        "SYS:WBStartup/Beam68Start",
                                        BEAM_CONFIG_ENVARC,
                                        BEAM_CONFIG_ENV,
                                        BEAM_CONFIG_SESSION,
                                        BEAM_CONFIG_SESSION ".bak",
                                        BEAM_CONFIG_SESSION ".new",
                                        "ENVARC:Beam68/Plugins/Clock.cfg",
                                        "ENVARC:Beam68/PluginQueries/qa.cache"};
        int cleared = !beam_control_running();
        for (i = 0; i < (int)(sizeof(removed) / sizeof(removed[0])); i++)
            cleared &= check(!exists(removed[i]), removed[i]);
        if (!check(cleared, "Remove settings clears program, resident, saved caches, plugin "
                            "settings, live config and session files"))
            goto finish;
    }
    if (!check(start_notification_fixture(),"Start private notification service-presence fixture"))goto finish;
    if (!check(install("Builds:New/Beam68", "Final fresh installation", QA_INSTALL) &&
                   version(argv[3]),
               "Fresh reinstall starts current version"))
        goto finish;
    beam_config_defaults(&cfg);
    if (!check(beam_config_read_active(&cfg) && !strcmp(cfg.hotkey, "rawkey control alt space") &&
                   cfg.theme == BEAM_THEME_MOCHA && cfg.plugin_file_count >= 19,
               "Fresh defaults use Mocha and Ctrl+Alt+Space"))
        goto finish;
    for (i = 0; i < cfg.plugin_file_count; i++)
        if (!check(beam_plugin_enabled(&cfg, cfg.plugin_files[i]) == (i < 6), cfg.plugin_files[i]))
            goto finish;
    if(!check(notifications_enabled(1),"Fresh GUI installation detects the running notification service"))goto finish;
    if(!check(disable_notifications(),"User can disable notification delivery while the service remains running"))goto finish;
    if(!check(install("Builds:New/Beam68","Update with notifications explicitly disabled",QA_INSTALL) && notifications_enabled(0),
              "GUI update keeps explicit notification off instead of enabling it again"))goto finish;
    stop_notification_fixture();
    if (!check(run(CTL " QUITWAIT") == 0, "Fresh resident stops cleanly"))
        goto finish;
    if (exists("Builds:extended-qa") && !advanced_qa(argv[3]))
        goto finish;
    fputs("PASS: automated Installer lifecycle completed.\n", proof);
    ok = 1;
finish:
    stop_notification_fixture();driver_command(QA_STOP, NULL);
    fclose(proof);
    return ok ? 0 : 20;
}
int main(int argc, char **argv)
{
    return beam_run_with_stack(65536UL, qa, argc, argv);
}
