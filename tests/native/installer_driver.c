/* Test-only native Installer driver. Run only through test-installer.py's
 * disposable AmigaMac guest. Production Install scripts are never modified.
 * Intuition gadget notifications exercise the real Installer's event handler;
 * this does not certify physical mouse/keyboard delivery. */
#include "installer_driver.h"
#include "stack_guard.h"
#include <dos/dos.h>
#include <exec/memory.h>
#include <exec/types.h>
#include <intuition/intuitionbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>
struct IntuitionBase *IntuitionBase;
static char events[8192];
static unsigned int used;
#define QA_LOG(...)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (used + 1 < sizeof(events))                                                             \
        {                                                                                          \
            int n = snprintf(events + used, sizeof(events) - used, __VA_ARGS__);                   \
            if (n > 0)                                                                             \
                used += (unsigned int)n < sizeof(events) - used ? (unsigned int)n                  \
                                                                : sizeof(events) - used - 1;       \
        }                                                                                          \
    } while (0)
static int matches(const char *title, const char *prefix)
{
    size_t n = strlen(prefix);
    return title && n && !strncmp(title, prefix, n) && (!title[n] || title[n] == ' ');
}
static int driver(int argc, char **argv)
{
    struct MsgPort *control = NULL, *reply = NULL;
    struct IntuiMessage *pending = NULL;
    struct InstallerCommand *command;
    FILE *log = NULL;
    int mode = 0, phase = 0, stop = 0, count = 0, failed = 0, loops = 0;
    int level = 0, cancel = 0, destination = 0, target_set = 0, autostart = 1, bool_count = 0;
    struct Task *installer_task = NULL;
    char title[100] = "";
    if (argc != 2 || strcmp(argv[1], "DISPOSABLE-QA"))
        return 20;
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    if (!IntuitionBase)
        return 20;
    control = CreateMsgPort();
    reply = CreateMsgPort();
    if (!control || !reply)
        goto finish;
    control->mp_Node.ln_Name = QA_DRIVER_PORT;
    Forbid();
    if (FindPort(QA_DRIVER_PORT))
    {
        Permit();
        goto finish;
    }
    AddPort(control);
    Permit();
    log = fopen("AutoRun:installer-driver.log", "w");
    if (!log)
        goto remove;
    while (!stop)
    {
        if (pending && GetMsg(reply))
        {
            FreeVec(pending);
            pending = NULL;
        }
        /* A command is acknowledged only after the last UI notification has
         * been returned, so the runner can safely destroy or replace windows. */
        while (!pending && (command = (struct InstallerCommand *)GetMsg(control)))
        {
            mode = command->action;
            level = command->level;
            cancel = command->cancel;
            destination = command->destination;
            autostart = command->autostart;
            target_set = bool_count = 0;
            installer_task = NULL;
            phase = count = 0;
            strncpy(title, command->title, sizeof(title) - 1);
            title[sizeof(title) - 1] = 0;
            command->result = !failed;
            if (mode == QA_STOP)
                stop = 1;
            if (level < 0 || level > 2 || mode < QA_DISARM || mode > QA_STOP ||
                (mode != QA_DISARM && mode != QA_STOP &&
                 strcmp(title, "Builds:Old/Beam68/Install") &&
                 strcmp(title, "Builds:New/Beam68/Install")))
            {
                command->result = 0;
                mode = 0;
            }
            fprintf(log, "COMMAND mode=%d title=%s prior_failure=%d\n", mode, title, failed);
            fflush(log);
            ReplyMsg((struct Message *)command);
        }
        if (mode > QA_DISARM && mode < QA_STOP && !pending && count < 256 && !failed)
        {
            struct Screen *screen;
            struct Window *window, *target = NULL;
            struct Gadget *gadget, *proceed = NULL, *radio[4];
            unsigned int radios = 0;
            used = 0;
            Forbid();
            for (screen = IntuitionBase->FirstScreen; screen && !target;
                 screen = screen->NextScreen)
                for (window = screen->FirstWindow; window && !target; window = window->NextWindow)
                {
                    if (!matches((const char *)window->Title, title) &&
                        !(cancel && installer_task && window->UserPort &&
                          window->UserPort->mp_SigTask == installer_task))
                        continue;
                    radios = 0;
                    proceed = NULL;
                    for (gadget = window->FirstGadget; gadget; gadget = gadget->NextGadget)
                    {
                        if (gadget->GadgetType == GTYP_BOOLGADGET && gadget->Width == 16 &&
                            gadget->Height == 9 && radios < 4)
                            radio[radios++] = gadget;
                        if (gadget->GadgetType == GTYP_CUSTOMGADGET &&
                            !(gadget->Flags & GFLG_DISABLED))
                        {
                            if ((gadget->GadgetID == (cancel && phase == 0 ? 91 : 90)) &&
                                !(mode != QA_INSTALL && (phase == 2 || phase == 3)))
                                proceed = gadget;
                            if (mode == QA_INSTALL && (level > 0 || (cancel && phase > 0)) &&
                                gadget->GadgetID ==
                                    ((level > 0 && !bool_count && !autostart) ? 1 : 2) &&
                                !proceed)
                                proceed = gadget;
                            if (mode != QA_INSTALL && (phase == 2 || phase == 3) &&
                                gadget->GadgetID ==
                                    ((phase == 3 && mode == QA_UNINSTALL_REMOVE) ? 1 : 2))
                                proceed = gadget;
                        }
                    }
                    if (!proceed && loops % 10 == 0)
                    {
                        QA_LOG("WAIT phase=%d title=%.100s\n", phase, (char *)window->Title);
                        for (gadget = window->FirstGadget; gadget; gadget = gadget->NextGadget)
                            QA_LOG(" GADGET id=%u type=%u flags=%u x=%d y=%d w=%d h=%d\n",
                                   gadget->GadgetID, gadget->GadgetType, gadget->Flags,
                                   gadget->LeftEdge, gadget->TopEdge, gadget->Width,
                                   gadget->Height);
                    }
                    if (proceed)
                        target = window;
                }
            if (target && target->UserPort)
            {
                struct Gadget *chosen = proceed;
                int radio_action = 0;
                if (!installer_task)
                    installer_task = target->UserPort->mp_SigTask;
                QA_LOG("FORM phase=%d radios=%u title=%.100s\n", phase, radios,
                       (char *)target->Title);
                for (gadget = target->FirstGadget; gadget; gadget = gadget->NextGadget)
                    QA_LOG(" GADGET id=%u type=%u flags=%u x=%d y=%d w=%d h=%d\n", gadget->GadgetID,
                           gadget->GadgetType, gadget->Flags, gadget->LeftEdge, gadget->TopEdge,
                           gadget->Width, gadget->Height);
                /* Published AmigaOS Installer: welcome has three user levels;
                 * maintenance has two radio choices. Sort by vertical position
                 * instead of relying on linked-list ordering. */
                if (radios)
                {
                    unsigned int i, j;
                    for (i = 0; i < radios; i++)
                        for (j = i + 1; j < radios; j++)
                            if (radio[j]->TopEdge < radio[i]->TopEdge)
                            {
                                struct Gadget *swap = radio[i];
                                radio[i] = radio[j];
                                radio[j] = swap;
                            }
                }
                if (phase == 0)
                {
                    if (radios != 3)
                        failed = 1;
                    else if (!cancel && !(radio[level]->Flags & GFLG_SELECTED))
                    {
                        chosen = radio[level];
                        radio_action = 1;
                    }
                }
                else if (phase == 1 && mode != QA_INSTALL)
                {
                    if (radios != 2)
                        failed = 1;
                    else if (!(radio[1]->Flags & GFLG_SELECTED))
                    {
                        chosen = radio[1];
                        radio_action = 1;
                    }
                }
                else if ((phase == 2 || phase == 3) && mode != QA_INSTALL)
                {
                    if (radios)
                        failed = 1;
                }
                if (destination && !target_set && phase > 0)
                    for (gadget = target->FirstGadget; gadget; gadget = gadget->NextGadget)
                    {
                        if (gadget->GadgetType == GTYP_STRGADGET && gadget->SpecialInfo)
                        {
                            struct StringInfo *info = (struct StringInfo *)gadget->SpecialInfo;
                            if (info->Buffer && (!strcmp((char *)info->Buffer, "SYS:Utilities") ||
                                                 !strcmp((char *)info->Buffer, "SYS:Utilities/")))
                            {
                                const char *path = "Beam68QASmall:";
                                if ((size_t)info->MaxChars <= strlen(path))
                                {
                                    failed = 1;
                                    break;
                                }
                                strcpy((char *)info->Buffer, path);
                                info->NumChars = info->BufferPos = (WORD)strlen(path);
                                chosen = gadget;
                                radio_action = 2;
                                target_set = 1;
                                QA_LOG("DESTINATION Beam68QASmall:\n");
                                break;
                            }
                        }
                    }
                if (!failed)
                {
                    pending = AllocVec(sizeof(*pending), MEMF_PUBLIC | MEMF_CLEAR);
                    if (!pending)
                        failed = 1;
                    else
                    {
                        if (radio_action == 1)
                        {
                            unsigned int i;
                            for (i = 0; i < radios; i++)
                                radio[i]->Flags &= ~GFLG_SELECTED;
                            chosen->Flags |= GFLG_SELECTED;
                        }
                        pending->ExecMessage.mn_Length = sizeof(*pending);
                        pending->ExecMessage.mn_ReplyPort = reply;
                        pending->Class = IDCMP_GADGETUP;
                        pending->IAddress = chosen;
                        pending->IDCMPWindow = target;
                        pending->MouseX = chosen->LeftEdge + chosen->Width / 2;
                        pending->MouseY = chosen->TopEdge + chosen->Height / 2;
                        PutMsg(target->UserPort, (struct Message *)pending);
                        count++;
                        QA_LOG("ACTION id=%u radio=%d count=%d\n", chosen->GadgetID, radio_action,
                               count);
                        if (!radio_action)
                        {
                            if (mode == QA_INSTALL &&
                                (chosen->GadgetID == 1 || chosen->GadgetID == 2))
                                bool_count++;
                            phase++;
                        }
                    }
                }
                if (failed)
                    QA_LOG("FAIL: unexpected Installer form or allocation failure; automation "
                           "stopped\n");
            }
            Permit();
            if (used)
                fwrite(events, 1, used, log);
            fflush(log);
        }
        if (SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)
            stop = 1;
        loops++;
        if (!stop)
            Delay(25);
    }
remove:
    Forbid();
    RemPort(control);
    Permit();
finish:
    if (log)
        fclose(log);
    if (control)
        DeleteMsgPort(control);
    /* Never free a message still owned by Installer after an interrupted run. */
    if (reply && !pending)
        DeleteMsgPort(reply);
    CloseLibrary((struct Library *)IntuitionBase);
    return failed ? 20 : 0;
}
int main(int argc, char **argv)
{
    return beam_run_with_stack(32768UL, driver, argc, argv);
}
