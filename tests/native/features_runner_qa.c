#include <dos/dos.h>
#include <dos/dostags.h>
#include <proto/dos.h>
#include <stdio.h>
#include "stack_guard.h"
static int qa(int argc,char **argv)
{
    static const char *commands[]={
        "Builds:Beam68LauncherUIQA >AutoRun:launcher-features.log",
        "Builds:Beam68ReadinessQA PREFSQA >AutoRun:preferences-features.log",
        "Builds:Beam68/Beam68Prefs LAYOUTQA 200 >AutoRun:preferences-200.log",
        "Builds:Beam68/Beam68Prefs LAYOUTQA 256 >AutoRun:preferences-256.log",
        "Builds:Beam68/Beam68Prefs LAYOUTQA 400 >AutoRun:preferences-400.log",
        "Builds:Beam68/Beam68Prefs SETTINGSQA >AutoRun:plugin-settings.log",
        "Builds:Beam68AminetCompletionQA >AutoRun:aminet-resume-ui.log",
        "Builds:AminetResumeQA >AutoRun:aminet-resume-transport.log",
        "Builds:Beam68NotificationsQA >AutoRun:notifications.log"
    };
    int i;LONG code;FILE *proof;(void)argc;(void)argv;
    proof=fopen("AutoRun:eight-features-proof.txt","w");if(!proof)return 20;
    for(i=0;i<(int)(sizeof(commands)/sizeof(commands[0]));i++) {
        fprintf(proof,"START %d %s\n",i+1,commands[i]);fflush(proof);
        code=SystemTags((STRPTR)commands[i],NP_StackSize,65536UL,TAG_DONE);
        fprintf(proof,"EXIT %ld\n",code);fflush(proof);if(code){fclose(proof);return 20;}
    }
    fputs("PASS: all feature checks completed.\n",proof);fclose(proof);return 0;
}
int main(int argc,char **argv){return beam_run_with_stack(65536UL,qa,argc,argv);}
