/* Optional integration checks with separately obtained browser runtimes. */
#define main wikipedia_plugin_main
#include "../../Plugins/Wikipedia/Wikipedia.c"
#undef main
#include <proto/openurl.h>
#include <rexx/storage.h>
#include <proto/rexxsyslib.h>
#include <exec/memory.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuitionbase.h>
#include "rexx_message.h"
struct Library *OpenURLBase;struct RxsLib *RexxSysBase;
static int failures;
static void record(int ok,const char *label)
{printf("%s: %s\n",ok?"PASS":"FAIL",label);fflush(stdout);if(!ok)++failures;}
static int rexx(const char *port,const char *text,char *out,int cap)
{
    struct MsgPort *reply=CreateMsgPort(),*target;struct RexxMsg *m;int i,result=20;
    if(!reply)return 20;
    m=beam_rexx_message_create(reply,text,1);if(!m){DeleteMsgPort(reply);return 20;}
    Forbid();target=FindPort((STRPTR)port);if(target)PutMsg(target,(struct Message *)m);Permit();
    if(target){
        for(i=0;i<1000;i++){if(GetMsg(reply))break;Delay(1);}
        if(i==1000){Forbid();reply->mp_Flags=PA_IGNORE;Permit();printf("REXX TIMEOUT %s %s\n",port,text);return 20;}
        result=(int)m->rm_Result1;
        if(out && cap){beam_plugin_copy(out,!result && m->rm_Result2?(char *)m->rm_Result2:"",cap);}
        if(!result && m->rm_Result2)DeleteArgstring((UBYTE *)m->rm_Result2);
    }
    beam_rexx_message_delete(m);DeleteMsgPort(reply);return result;
}
static int wait_url(const char *port,const char *wanted)
{
    int i;char value[256];
    for(i=0;i<60;i++){value[0]=0;if(!rexx(port,beam_ascii_equal(port,"IBROWSE")?"QUERY ITEM=URL":"GETURL",value,sizeof(value)) && strstr(value,wanted))return 1;Delay(5);}
    printf("URL actual=%s wanted=%s\n",value,wanted);return 0;
}
static void log_ports(void)
{
    struct List *ports=&((struct ExecBase *)SysBase)->PortList;struct Node *node;
    char names[128][64];int n=0,i;
    Forbid();for(node=ports->lh_Head;node->ln_Succ && n<128;node=node->ln_Succ){
        if(node->ln_Name){strncpy(names[n],node->ln_Name,63);names[n++][63]=0;}}
    Permit();
    for(i=0;i<n;i++)printf("PORT %s\n",names[i]);
}
static int browser_windows(const char *needle)
{
    static char titles[64][160];struct Screen *screen;struct Window *w;int n=0,i,found=0;
    Forbid();for(screen=IntuitionBase->FirstScreen;screen;screen=screen->NextScreen)
        for(w=screen->FirstWindow;w && n<64;w=w->NextWindow)if(w->Title){strncpy(titles[n],(char *)w->Title,159);titles[n++][159]=0;}
    Permit();for(i=0;i<n;i++){printf("WINDOW %s\n",titles[i]);if(beam_ascii_contains(titles[i],needle))found=1;}return found;
}
static int browser_menu(struct Task *owner,const char *wanted,int close_tab)
{
    struct Screen *screen;struct Window *target=NULL,*w;struct Menu *menu;struct MenuItem *item,*sub;
    int mn,in,sn,code=-1,n=0,i;static char labels[512][100];static int codes[512];
    struct IntuiMessage event;struct MsgPort *reply;
    Forbid();
    for(screen=IntuitionBase->FirstScreen;screen && !target;screen=screen->NextScreen)
        for(w=screen->FirstWindow;w;w=w->NextWindow)
            if(w->UserPort && w->UserPort->mp_SigTask==owner){target=w;break;}
    if(target)for(menu=target->MenuStrip,mn=0;menu;menu=menu->NextMenu,mn++)
        for(item=menu->FirstItem,in=0;item;item=item->NextItem,in++){
            if((item->Flags&ITEMTEXT) && item->ItemFill && n<512){
                char *label=(char *)((struct IntuiText *)item->ItemFill)->IText;
                if(label){strncpy(labels[n],label,99);labels[n][99]=0;codes[n++]=FULLMENUNUM(mn,in,NOSUB);}
            }
            for(sub=item->SubItem,sn=0;sub;sub=sub->NextItem,sn++)if((sub->Flags&ITEMTEXT) && sub->ItemFill && n<512){
                char *label=(char *)((struct IntuiText *)sub->ItemFill)->IText;
                if(label){strncpy(labels[n],label,99);labels[n][99]=0;codes[n++]=FULLMENUNUM(mn,in,sn);}
            }
        }
    Permit();
    for(i=0;i<n;i++){
        if(close_tab && (beam_ascii_contains(labels[i],"tab") || beam_ascii_contains(labels[i],"fixture")))printf("MENU %s\n",labels[i]);
        if(close_tab?(beam_ascii_contains(labels[i],"close") && beam_ascii_contains(labels[i],"tab") &&
           !beam_ascii_contains(labels[i],"all") && !beam_ascii_contains(labels[i],"other")):beam_ascii_contains(labels[i],wanted)){
            code=codes[i];printf("MENU ACTION %s\n",labels[i]);break;
        }
    }
    if(!target || !target->UserPort || code<0){printf("Requested browser menu item not found\n");return 0;}
    {struct MenuItem *picked=ItemAddress(target->MenuStrip,(UWORD)code);if(!picked)return 0;picked->NextSelect=MENUNULL;}
    reply=CreateMsgPort();if(!reply)return 0;
    memset(&event,0,sizeof(event));event.ExecMessage.mn_ReplyPort=reply;event.ExecMessage.mn_Length=sizeof(event);
    event.Class=IDCMP_MENUPICK;event.Code=(UWORD)code;event.IDCMPWindow=target;
    PutMsg(target->UserPort,(struct Message *)&event);WaitPort(reply);GetMsg(reply);DeleteMsgPort(reply);return 1;
}
/* Use the browser's documented Amiga-W shortcut through the normal input path. */
static int close_active_tab(struct Task *owner)
{
    struct MsgPort *reply=CreateMsgPort();struct IOStdReq *io;
    struct Screen *screen;struct Window *target=NULL,*w;struct InputEvent event;int ok=0;
    if(!reply)return 0;
    io=(struct IOStdReq *)CreateIORequest(reply,sizeof(*io));
    if(io && !OpenDevice((STRPTR)"input.device",0,(struct IORequest *)io,0)){
        Forbid();for(screen=IntuitionBase->FirstScreen;screen && !target;screen=screen->NextScreen)
            for(w=screen->FirstWindow;w;w=w->NextWindow)
                if(w->UserPort && w->UserPort->mp_SigTask==owner && w->MenuStrip){target=w;break;}
        Permit();
        if(target){ActivateWindow(target);Delay(10);memset(&event,0,sizeof(event));
            event.ie_Class=IECLASS_RAWKEY;event.ie_Code=0x11;event.ie_Qualifier=IEQUALIFIER_RCOMMAND;
            io->io_Command=IND_WRITEEVENT;io->io_Data=&event;io->io_Length=sizeof(event);
            ok=DoIO((struct IORequest *)io)==0;event.ie_Code|=IECODE_UP_PREFIX;DoIO((struct IORequest *)io);
        }
        CloseDevice((struct IORequest *)io);
    }
    if(io)DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(reply);return ok;
}
static int qa_copy(const char *source,const char *target)
{
    BPTR in=Open((STRPTR)source,MODE_OLDFILE),out=0;char bytes[4096];LONG n;int ok=0;
    if(!in)return 0;
    out=Open((STRPTR)target,MODE_NEWFILE);
    if(out){ok=1;while((n=Read(in,bytes,sizeof(bytes)))>0)if(Write(out,bytes,n)!=n){ok=0;break;}if(n<0)ok=0;Close(out);}
    Close(in);return ok;
}
static int real_main(int argc,char **argv)
{
    struct URL_Prefs prefs,*original;struct URL_BrowserNode browser;
    struct TagItem no_save[]={{URL_SetPrefs_Save,FALSE},{TAG_DONE,0}};
    struct MsgPort *port,*after;struct Task *task;int i,b;LONG completion=20;
    int chosen=argc>1?atoi(argv[1]):-1,server_port=0,direct=0,isolated=0;FILE *server;
    for(i=2;i<argc;i++){if(!strcmp(argv[i],"direct"))direct=1;if(!strcmp(argv[i],"isolated"))isolated=1;}
    if(!isolated || chosen<0 || chosen>4){puts("Run through the disposable browser QA wrapper.");return 20;}
    char launch[512],url1[240],url2[240],command_text[280],value[256],original_window[24],original_tab[24];
    static const char *names[]={"Amelinium","Tachyon","NetSurfSuite/NetSurf","IBrowseSuite/IBrowse"};static const char *ports[]={"AMELINIUM.1","TACHYON","NETSURF","IBROWSE"};
    static const char *base_ports[]={"AMELINIUM","TACHYON","NETSURF","IBROWSE"};
    (void)argc;(void)argv;setbuf(stdout,NULL);
    OpenURLBase=OpenLibrary("Builds:openurl.library",7);RexxSysBase=(struct RxsLib *)OpenLibrary("rexxsyslib.library",0);
    if(!OpenURLBase || !RexxSysBase)return 20;
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    original=URL_GetPrefsA(NULL);if(!original)return 20;
    strcpy(openurl,"Builds:OpenURL");
    if(chosen==2 || chosen==3){BPTR directory;
        directory=CreateDir((STRPTR)"LIBS:AmiSSL");if(directory)UnLock(directory);
        record(qa_copy("Builds:AmiSSLSuite/Libs/AmigaOS3/amisslmaster.library","LIBS:amisslmaster.library"),"Install public AmiSSL master in disposable guest");
        record(qa_copy("Builds:AmiSSLSuite/Libs/AmigaOS3/AmiSSL/68020-40/amissl_v41x.library","LIBS:AmiSSL/amissl_v41x.library"),"Install public AmiSSL 6 runtime in disposable guest");
    }
    printf("MEMORY available=%lu total=%lu\n",AvailMem(MEMF_ANY),AvailMem(MEMF_TOTAL));
    DeleteFile((STRPTR)"T:beam-browser-port");DeleteFile((STRPTR)"T:beam-browser-stop");
    record(SystemTags((STRPTR)"Builds:BrowserHTTPFixture",SYS_Asynch,TRUE,TAG_DONE)!=-1,"Start local HTTP fixture");
    for(i=0;i<200 && !server_port;i++){server=fopen("T:beam-browser-port","r");if(server){fscanf(server,"%d",&server_port);fclose(server);}if(!server_port)Delay(1);}
    record(server_port>0,"Local fixture listener is ready");
    snprintf(url1,sizeof(url1),"http://127.0.0.1:%d/first.html",server_port);snprintf(url2,sizeof(url2),"http://127.0.0.1:%d/second.html",server_port);
    for(b=0;b<4;b++){
        if(chosen>=0 && chosen!=b)continue;
        snprintf(launch,sizeof(launch),"\"Builds:%s\" \"%s\" %s >AutoRun:browser-start.log",names[b],url1,b?"":"-wb -lang english");
        if(b==2)snprintf(launch,sizeof(launch),"\"Builds:%s\" URL=\"%s\" --pubscreen_name=Workbench >AutoRun:browser-start.log",names[b],url1);
        if(b==2){BPTR assign=Lock((STRPTR)"Builds:NetSurfSuite",ACCESS_READ);if(assign)AssignLock((STRPTR)"NetSurf",assign);}
        printf("BROWSER %s\n",names[b]);
        record(SystemTags((STRPTR)launch,SYS_Asynch,TRUE,TAG_DONE)!=-1,"Launch real browser in disposable guest");
        port=NULL;for(i=0;i<1500;i++){Forbid();port=FindPort((STRPTR)ports[b]);Permit();if(port)break;Delay(1);}
        if(!port){record(0,"Browser exposes its documented ARexx port");browser_windows("");log_ports();continue;}
        if(b==3){snprintf(command_text,sizeof(command_text),"GOTOURL \"%s\"",url1);record(rexx(ports[b],command_text,NULL,0)==0,"Load first page in the demo's existing tab");}
        task=port->mp_SigTask;record(wait_url(ports[b],"first.html"),"Original fixture page is loaded");
        original_tab[0]=original_window[0]=0;
        if(b==2){rexx(ports[b],"ACTIVE TAB",original_tab,sizeof(original_tab));rexx(ports[b],"ACTIVE",original_window,sizeof(original_window));}
        if(b==3)rexx(ports[b],"QUERY ITEM=ACTIVEBROWSERNR",original_tab,sizeof(original_tab));
        printf("ORIGINAL window=%s tab=%s\n",original_window,original_tab);
        memset(&prefs,0,sizeof(prefs));memset(&browser,0,sizeof(browser));
        prefs.up_Version=PREFS_VERSION;prefs.up_DefShow=prefs.up_DefBringToFront=prefs.up_DefLaunch=TRUE;
        NewList((struct List *)&prefs.up_BrowserList);NewList((struct List *)&prefs.up_MailerList);NewList((struct List *)&prefs.up_FTPList);
        beam_plugin_copy(browser.ubn_Name,names[b],sizeof(browser.ubn_Name));
        strcpy(browser.ubn_Path,"C:Echo >AutoRun:unexpected-browser-launch.txt \"%u\"");
        strcpy(browser.ubn_Port,base_ports[b]);strcpy(browser.ubn_OpenURLCmd,"OPEN \"%u\"");strcpy(browser.ubn_OpenURLWCmd,b==2?"OPEN \"%u\" NEWTAB ACTIVE":"NEWTAB %u");
        AddTail((struct List *)&prefs.up_BrowserList,(struct Node *)&browser);record(URL_SetPrefsA(&prefs,no_save),"Configure actual browser new-tab profile");
        /* Same command path as open_article, with a local page rather than an Internet dependency. */
        snprintf(command_text,sizeof(command_text),"\"%s\" NEWWIN",url2);
        if(direct){
            snprintf(command_text,sizeof(command_text),"NEWTAB \"%s\"",url2);
            record(rexx(ports[b],command_text,NULL,0)==0,"Documented direct ARexx NEWTAB command is accepted");
        }else{
            record(beam_command_start_article(&command_job,openurl,url2),"Submit local article through the tracked OpenURL command");
            for(i=0;i<1500 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
            record(!command_job.worker && completion==0,"OpenURL executable reports success");beam_command_close(&command_job);
        }
        if(b==3){
            int loaded=0;for(i=0;i<60 && !loaded;i++){int tab;
                for(tab=1;tab<=2;tab++){snprintf(command_text,sizeof(command_text),"QUERY ITEM=URL BROWSERNR=%d",tab);
                    value[0]=0;if(!rexx(ports[b],command_text,value,sizeof(value)) && strstr(value,"second.html"))loaded=1;}
                if(!loaded)Delay(5);
            }
            record(loaded,"Browser loads the requested page in a tab");
        }else record(wait_url(ports[b],"second.html"),"Browser displays the requested page");
        Forbid();after=FindPort((STRPTR)ports[b]);Permit();
        record(after==port && after->mp_SigTask==task,"The original browser task and ARexx port are reused");
        {BPTR l=Lock((STRPTR)"AutoRun:unexpected-browser-launch.txt",ACCESS_READ);record(l==0,"OpenURL does not launch a second instance");if(l)UnLock(l);}
        value[0]=0;rexx(ports[b],b==3?"QUERY ITEM=TITLE":"GETTITLE",value,sizeof(value));printf("BROWSER TITLE %s\n",value);
        if(b>=2){
            if(b==2)snprintf(command_text,sizeof(command_text),"GETURL W=%s T=%s",original_window,original_tab);
            else snprintf(command_text,sizeof(command_text),"QUERY ITEM=URL BROWSERNR=%s",original_tab);
            value[0]=0;record(rexx(ports[b],command_text,value,sizeof(value))==0 && strstr(value,"first.html"),"Original page is preserved in its original tab");
        }else{
            record(b==0?close_active_tab(task):browser_menu(task,NULL,1),"Close the new tab through the browser interface");
            {int original_available=0;
             if(b==0){
                 /* A fresh Amelinium profile also opens its own Plugins tab.
                    Traverse only these disposable startup tabs, not browser history. */
                 int tab;for(tab=0;tab<4;tab++){
                     Delay(10);value[0]=0;rexx(ports[b],"GETURL",value,sizeof(value));
                     printf("RETAINED TAB %s\n",value);
                     if(strstr(value,"first.html")){original_available=1;break;}
                     if(!beam_ascii_contains(value,"amelinium://") || !close_active_tab(task))break;
                 }
             }else original_available=wait_url(ports[b],"first.html");
             record(original_available,"The original tab remains available after the handoff");}
        }
        puts("CLEANUP pending browser request");beam_browser_cleanup();puts("CLEANUP browser request complete");
        /* The host destroys these disposable browser instances after the test. */
    }
    /* AmiFire currently documents no ARexx/new-tab CLI command. Inventory a real instance without sending an unknown packet type. */
    if(chosen==4){
    snprintf(launch,sizeof(launch),"\"Builds:AmiFireSuite/AmiFire\" SAFEMODE \"%s\" >AutoRun:browser-start.log",url1);
    record(SystemTags((STRPTR)launch,SYS_Asynch,TRUE,TAG_DONE)!=-1,"Launch real AmiFire for integration inventory");
    port=NULL;for(i=0;i<500;i++){Forbid();port=FindPort((STRPTR)"AMIFIRE");if(!port)port=FindPort((STRPTR)"AMIFIRE.1");Permit();if(port)break;Delay(1);}
    record(browser_windows("AmiFire"),"Real AmiFire window opened with its packaged resources");
    log_ports();
    if(port){int rc;char name[64];strncpy(name,port->mp_Node.ln_Name,sizeof(name)-1);name[sizeof(name)-1]=0;
        rc=rexx(name,"HELP",value,sizeof(value));printf("AMIFIRE HELP rc=%d result=%s\n",rc,value);
        snprintf(command_text,sizeof(command_text),"NEWTAB %s",url2);rc=rexx(name,command_text,value,sizeof(value));printf("AMIFIRE NEWTAB rc=%d result=%s\n",rc,value);
        if(!rc){rc=rexx(name,"GETURL",value,sizeof(value));printf("AMIFIRE GETURL rc=%d result=%s\n",rc,value);}
    }else puts("AMIFIRE COMPATIBILITY: no AMIFIRE or AMIFIRE.1 ARexx port available");
    }
    puts("CLEANUP local fixture");server=fopen("T:beam-browser-stop","w");if(server){fputs("stop",server);fclose(server);}
    /* The wrapper destroys the whole private guest, including its in-use
       preferences. Do not race a live external browser by restoring a profile
       while it is still processing its own asynchronous startup. */
    puts("CLEANUP free profile snapshot; private profile ends with the guest");URL_FreePrefsA(original,NULL);puts("CLEANUP close libraries");
    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)RexxSysBase);CloseLibrary(OpenURLBase);
    puts(failures?"Real browser QA: FAIL":"Real browser QA: PASS");return failures?20:0;
}
int main(int argc,char **argv){return beam_run_with_stack(65536UL,real_main,argc,argv);}
