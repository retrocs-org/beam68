/* Optional integration test with the official OpenURL SDK/runtime.
 * Run only through a disposable Workbench --test guest. */
#define main wikipedia_plugin_main
#include "../../Plugins/Wikipedia/Wikipedia.c"
#undef main
#include <proto/openurl.h>
#include <rexx/storage.h>
#include <proto/rexxsyslib.h>
struct Library *OpenURLBase;
struct RxsLib *RexxSysBase;
static int failures;
static void check_browser(int ok,const char *label)
{printf("%s: %s\n",ok?"PASS":"FAIL",label);fflush(stdout);if(!ok)++failures;}
static int file_exists(const char *path)
{BPTR lock=Lock((STRPTR)path,ACCESS_READ);if(lock)UnLock(lock);return lock!=0;}
static int browser_qa(int argc,char **argv)
{
    struct URL_Prefs prefs,*original=NULL;
    struct URL_BrowserNode browser;
    struct TagItem no_save[]={{URL_SetPrefs_Save,FALSE},{TAG_DONE,0}};
    struct MsgPort *port=NULL;struct RexxMsg *message=NULL;
    int i;LONG completion=20;char expected[280];(void)argc;(void)argv;setbuf(stdout,NULL);
    /* The test command opens this same library by its ordinary library name. */
    OpenURLBase=OpenLibrary("Builds:openurl.library",7);
    RexxSysBase=(struct RxsLib *)OpenLibrary("rexxsyslib.library",0);
    if(!OpenURLBase || !RexxSysBase){check_browser(0,"Open official OpenURL runtime and ARexx library");goto done;}
    original=URL_GetPrefsA(NULL);
    if(!original){check_browser(0,"Snapshot disposable OpenURL preferences");goto done;}
    memset(&prefs,0,sizeof(prefs));memset(&browser,0,sizeof(browser));
    prefs.up_Version=PREFS_VERSION;prefs.up_DefShow=prefs.up_DefBringToFront=prefs.up_DefLaunch=TRUE;
    NewList((struct List *)&prefs.up_BrowserList);NewList((struct List *)&prefs.up_MailerList);NewList((struct List *)&prefs.up_FTPList);
    strcpy(browser.ubn_Name,"Beam68 browser fixture");
    strcpy(browser.ubn_Path,"C:Echo >AutoRun:wiki-browser-started.txt \"%u\"");
    strcpy(browser.ubn_Port,"BEAM68_WIKI_BROWSER");
    strcpy(browser.ubn_OpenURLCmd,"OPEN %u");strcpy(browser.ubn_OpenURLWCmd,"NEWTAB %u");
    AddTail((struct List *)&prefs.up_BrowserList,(struct Node *)&browser);
    if(!URL_SetPrefsA(&prefs,no_save)){check_browser(0,"Install disposable browser profile");goto done;}
    port=CreateMsgPort();if(!port){check_browser(0,"Create existing-browser fixture");goto done;}
    port->mp_Node.ln_Name=(STRPTR)"BEAM68_WIKI_BROWSER.1";Forbid();AddPort(port);Permit();
    strcpy(openurl,"Builds:OpenURL");strcpy(language,"en");
    DeleteFile((STRPTR)"AutoRun:wiki-browser-started.txt");
    check_browser(open_article(1980),"Wikipedia submits its article through the configured OpenURL executable");
    for(i=0;i<500 && !message;i++){message=(struct RexxMsg *)GetMsg(port);if(!message)Delay(1);}
    beam_wiki_article_url(language,1980,expected,sizeof(expected),0);
    {char request[300];snprintf(request,sizeof(request),"NEWTAB %s",expected);
     check_browser(message && message->rm_Args[0] && !strcmp((char *)message->rm_Args[0],request),
        "Running browser receives the article in a new tab instead of replacing its current page");}
    if(message)printf("OPENURL REXX recognized=%ld marker=%s action=%lx\n",(long)IsRexxMsg(message),message->rm_Node.mn_Node.ln_Name?(char *)message->rm_Node.mn_Node.ln_Name:"(null)",(unsigned long)message->rm_Action);
    if(message){message->rm_Result1=0;message->rm_Result2=0;ReplyMsg((struct Message *)message);message=NULL;}
    for(i=0;i<500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    check_browser(!command_job.worker && completion==0,"OpenURL completion is tracked without blocking the summary");
    check_browser(!file_exists("AutoRun:wiki-browser-started.txt"),"Existing browser is reused without launching another browser instance");
    for(i=0;i<3;i++){
        int tick,started;beam_browser_fail_after=i;started=open_article(1984);
        if(i==0)check_browser(!started && !command_job.worker,"Worker allocation failure leaves no active command");
        else{
            for(tick=0;tick<500 && !beam_command_poll(&command_job,&completion);tick++)Delay(1);
            check_browser(started && !command_job.worker && completion!=0 && !GetMsg(port),
                i==1?"Reply-port allocation failure releases the command":"ARexx allocation failure releases its passive reply port");
        }
        beam_command_close(&command_job);beam_browser_cleanup();
    }
    beam_browser_fail_after=-1;
    check_browser(open_article(1981),"Start acknowledged failure fixture");
    for(i=0;i<500 && !message;i++){message=(struct RexxMsg *)GetMsg(port);if(!message)Delay(1);}
    check_browser(message && IsRexxMsg(message),"Browser request has a valid ARexx identity");
    if(message){message->rm_Result1=10;message->rm_Result2=0;ReplyMsg((struct Message *)message);message=NULL;}
    for(i=0;i<500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    check_browser(!command_job.worker && completion==10 && strstr(command_job.notice,"rejected"),"Browser rejection is reported instead of spawning another instance");
    check_browser(open_article(1982),"Start unresponsive browser fixture");
    for(i=0;i<500 && !message;i++){message=(struct RexxMsg *)GetMsg(port);if(!message)Delay(1);}
    beam_command_cancel(&command_job);
    for(i=0;i<500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    check_browser(!command_job.worker && completion!=0,"Cancellation ends the wait without freeing the browser-owned packet");
    check_browser(open_article(1983),"A follow-up request is checked against outstanding delivery");
    for(i=0;i<500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    check_browser(!command_job.worker && completion!=0 && !GetMsg(port),"An unanswered request blocks duplicates and browser startup fallback");
    if(message){message->rm_Result1=0;message->rm_Result2=0;ReplyMsg((struct Message *)message);message=NULL;}
    beam_browser_cleanup();
    Forbid();RemPort(port);Permit();DeleteMsgPort(port);port=NULL;
    check_browser(open_article(1980),"Article can start the configured browser when none is running");
    for(i=0;i<500 && !file_exists("AutoRun:wiki-browser-started.txt");i++)Delay(1);
    check_browser(file_exists("AutoRun:wiki-browser-started.txt"),"Closed-browser fallback invokes the configured launch command");
    for(i=0;i<500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    strcpy(openurl,"T:MissingBeam68OpenURL");check_browser(open_article(1980),"Missing opener is checked by the tracked command");
    check_browser(!open_article(1980),"Duplicate article requests are rejected while a handoff is pending");
    for(i=0;i<500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    check_browser(!command_job.worker && completion!=0,"Missing opener produces a failure result for the summary");
done:
    beam_command_close(&command_job);
    beam_browser_cleanup();
    if(port){Forbid();RemPort(port);Permit();while((message=(struct RexxMsg *)GetMsg(port))){message->rm_Result1=20;ReplyMsg((struct Message *)message);}DeleteMsgPort(port);}
    if(original){URL_SetPrefsA(original,no_save);URL_FreePrefsA(original,NULL);}
    if(RexxSysBase)CloseLibrary((struct Library *)RexxSysBase);
    if(OpenURLBase)CloseLibrary(OpenURLBase);
    puts(failures?"Wikipedia browser QA: FAIL":"Wikipedia browser QA: PASS");return failures?20:0;
}
int main(int argc,char **argv){return beam_run_with_stack(65536UL,browser_qa,argc,argv);}
