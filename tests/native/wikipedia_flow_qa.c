/* Exercise real command execution, cancellation, retry and narrow summary UI. */
#include "plugin_locale.h"
static const char *qa_plugin_str(int id);
#define plugin_str qa_plugin_str
#define main wikipedia_plugin_main
#include "../../Plugins/Wikipedia/Wikipedia.c"
#undef main
#undef plugin_str
#include <proto/locale.h>
extern struct LocaleBase *LocaleBase;
static struct Catalog *qa_catalog;
static const char *qa_plugin_str(int id)
{return qa_catalog?(const char *)GetCatalogStr(qa_catalog,id,(STRPTR)beam68plugins_strings[id-1]):plugin_str(id);}
#include <exec/memory.h>
static int failures;
static volatile int driver_done,driver_failed;
static int scenario;
static void check_flow(int ok,const char *label)
{printf("%s: %s\n",ok?"PASS":"FAIL",label);fflush(stdout);if(!ok)++failures;}
static void mode_file(const char *text)
{FILE *f=fopen("T:wiki-qa-mode","w");if(f){fputs(text,f);fclose(f);}}
static int fixture(int argc,char **argv)
{
    char mode[32]="";int i,ticks;FILE *f=fopen("T:wiki-qa-mode","r");const char *output=NULL;
    if(f){fgets(mode,sizeof(mode),f);fclose(f);}
    f=fopen("T:wiki-qa-started","w");if(f){fputs("started",f);fclose(f);}
    if(!strcmp(mode,"slow"))FindTask(NULL)->tc_Node.ln_Name=(STRPTR)"Renamed Wikipedia command QA";
    for(ticks=0;ticks<(!strcmp(mode,"slow")?1000:10);ticks++){
        if(SetSignal(0,0)&SIGBREAKF_CTRL_C){f=fopen("T:wiki-qa-cancelled","w");if(f){fputs("cancelled",f);fclose(f);}return 20;}
        Delay(1);
    }
    for(i=1;i+1<argc;i++)if(!strcmp(argv[i],"-A")){
        FILE *identity=fopen("T:wiki-qa-agent","w");if(identity){fputs(argv[i+1],identity);fclose(identity);}
    }
    if(!strcmp(mode,"fail"))return 7;
    for(i=1;i+1<argc;i++)if(!strcmp(argv[i],"-o"))output=argv[i+1];
    if(!output)return 0;
    f=fopen(output,"w");if(!f)return 20;
    fputs("{\"query\":{\"pages\":[{\"pageid\":1980,\"title\":\"A long Wikipedia article title\",\"extract\":\"A summary with enough words to wrap across the narrow display. More text follows for keyboard scrolling and source attribution. This additional paragraph provides a longer excerpt for testing scrolling in a small window. The article continues with historical context, technical details and further examples so the source and licence remain reachable below the initial view.\"}]}}",f);fclose(f);return 0;
}
static int wait_status(const char *part)
{int i;for(i=0;i<600;i++){if(summary_ui.window && strstr(summary_ui.status,part))return 1;Delay(1);}printf("WAIT FAILED expected=%s status=%s\n",part,summary_ui.status);driver_failed=1;return 0;}
static int send_button(int gid)
{
    struct IntuiMessage event;struct MsgPort *reply=CreateMsgPort();struct Gadget *g;
    if(!reply || !summary_ui.window){driver_failed=1;return 0;}
    g=gid==2?summary_ui.open:gid==3?summary_ui.retry:summary_ui.close;
    memset(&event,0,sizeof(event));event.ExecMessage.mn_ReplyPort=reply;event.ExecMessage.mn_Length=sizeof(event);
    event.Class=IDCMP_GADGETUP;event.IAddress=g;event.IDCMPWindow=summary_ui.window;
    if(gid>=5){event.Class=IDCMP_MENUPICK;event.Code=FULLMENUNUM(0,gid-5,NOSUB);}
    PutMsg(summary_ui.window->UserPort,(struct Message *)&event);WaitPort(reply);GetMsg(reply);DeleteMsgPort(reply);return 1;
}
static LONG drive_summary(void)
{
    int i;char copied[2200];for(i=0;i<500 && !summary_ui.window;i++)Delay(1);
    if(!summary_ui.window){driver_failed=driver_done=1;return 20;}
    if(scenario==0){
        if(wait_status("Loading summary")){
            for(i=0;i<200;i++){BPTR l=Lock((STRPTR)"T:wiki-qa-started",ACCESS_READ);if(l){UnLock(l);break;}Delay(1);}
            if(!(summary_ui.open->Flags&GFLG_DISABLED) || !(summary_ui.retry->Flags&GFLG_DISABLED))driver_failed=1;
        }
        send_button(4);
    }else{
        if(wait_status("Request failed")){
            if(!strstr(error,"Cannot connect"))driver_failed=1;
            if(!(summary_ui.open->Flags&GFLG_DISABLED) || (summary_ui.retry->Flags&GFLG_DISABLED))driver_failed=1;
            mode_file("valid");send_button(3);
            if(wait_status("Summary loaded")){
                printf("NARROW width=%d height=%d count=%d visible=%d\n",summary_ui.width,summary_ui.height,summary_ui.count,summary_ui.visible);
                if(summary_ui.width>320 || summary_ui.height>200 || summary_ui.count<=summary_ui.visible ||
                   summary_ui.open->TopEdge<summary_ui.view->TopEdge+summary_ui.view->Height ||
                   summary_ui.close->LeftEdge+summary_ui.close->Width>summary_ui.width-4 ||
                   !strstr(summary_ui.body,"CC BY-SA"))driver_failed=1;
                send_button(5);
                if(!beam_clip_read(copied,sizeof(copied)) || strcmp(copied,summary_ui.body) || !strstr(copied,"CC BY-SA"))driver_failed=1;
                send_button(6);
                if(!beam_clip_read(copied,sizeof(copied)) || strcmp(copied,"https://en.wikipedia.org/?curid=1980"))driver_failed=1;
                mode_file("fail");send_button(2);
                if(wait_status("OpenURL failed (code 7)")){
                    if(summary_ui.open->Flags&GFLG_DISABLED)driver_failed=1;
                    mode_file("valid");send_button(2);
                    if(wait_status("Article sent")){
                        if(!(summary_ui.open->Flags&GFLG_DISABLED))driver_failed=1;
                        send_button(2); /* Synthetic repeat must still be ignored. */
                    }
                }
            }
        }
        send_button(4);
    }
    driver_done=1;return 0;
}
static int flow_main(int argc,char **argv)
{
    struct MsgPort *replies;struct Process *driver;struct Screen *screen;int i,ok;
    char *args[]={"WikiQA","-","-",BEAM68_REPLY_PORT,"1"};LONG completion;
    if(argc>1)return fixture(argc,argv);
    setbuf(stdout,NULL);
    mode_file("slow");DeleteFile((STRPTR)"T:wiki-qa-cancelled");
    check_flow(beam_command_start(&command_job,"Builds:WikiQA","fixture"),"Start tracked executable");
    check_flow(!beam_command_start(&command_job,"Builds:WikiQA","fixture"),"Reject a concurrent command");
    Delay(15);beam_command_cancel(&command_job);
    for(i=0;i<300 && !beam_command_poll(&command_job,&completion);i++)Delay(1);
    check_flow(!command_job.worker && command_job.cancelled && completion!=0,"Cancel joins the executable before releasing its job");beam_command_close(&command_job);
    {BPTR l=Lock((STRPTR)"T:wiki-qa-cancelled",ACCESS_READ);check_flow(l!=0,"Ctrl+C reaches a renamed executable task itself");if(l)UnLock(l);}
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    if(!IntuitionBase)return 20;
    screen=OpenScreenTags(NULL,SA_Width,320UL,SA_Height,200UL,SA_Depth,3UL,SA_DisplayID,0UL,
        SA_PubName,(ULONG)"BeamWikiQA",SA_Title,(ULONG)"Beam68 Wikipedia QA",TAG_DONE);
    check_flow(screen!=NULL,"Open 320 by 200 public test screen");
    if(!screen){CloseLibrary((struct Library *)IntuitionBase);return 20;}
    PubScreenStatus(screen,0);SetDefaultPubScreen((STRPTR)"BeamWikiQA");
    /* summary owns its library references; release our setup reference first. */
    CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",37);
    GadToolsBase=OpenLibrary("gadtools.library",39);GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    {
        int fail;ULONG before,after;
        wiki_ui_fail_after=-1;check_flow(summary_open(&summary_ui),"Warm summary resource caches");summary_close(&summary_ui);
        before=AvailMem(MEMF_ANY);
        for(fail=0;fail<10;fail++){
            wiki_ui_fail_after=fail;ok=summary_open(&summary_ui);summary_close(&summary_ui);
            check_flow(!ok && !summary_ui.window && !summary_ui.screen && !summary_ui.list && !summary_ui.menus,
                "Partial summary allocation failure cleans up its window, menus, gadgets and screen lock");
        }
        after=AvailMem(MEMF_ANY);check_flow(after+1024>=before,"Repeated partial window failures do not accumulate allocations");
        wiki_ui_fail_after=-1;check_flow(summary_open(&summary_ui),"Summary opens normally after low-memory failures");summary_close(&summary_ui);
    }
    {
        static const char *names[]={"deutsch","svenska"};int l;
        for(l=0;l<2;l++){
            char catalog[160];snprintf(catalog,sizeof(catalog),"Builds:Beam68/catalogs/%s/Beam68Plugins.catalog",names[l]);
            struct TagItem tags[]={{OC_Language,(ULONG)names[l]},{TAG_DONE,0}};
            beam68_catalog_close();LocaleBase=(struct LocaleBase *)OpenLibrary("locale.library",38);
            qa_catalog=LocaleBase?OpenCatalogA(NULL,(STRPTR)catalog,tags):NULL;
            check_flow(qa_catalog && strcmp(qa_plugin_str(PLMSG_WIKI_RETRY),"Retry") && strcmp(qa_plugin_str(PLMSG_WIKI_LOADING),"Loading summary..."),
                "Wikipedia buttons and loading status use the shipped translated catalog");
            check_flow(summary_open(&summary_ui),"Translated summary and Copy menu fit on the narrow screen");summary_close(&summary_ui);
            if(qa_catalog)CloseCatalog(qa_catalog);
            qa_catalog=NULL;
            if(LocaleBase)CloseLibrary((struct Library *)LocaleBase);
            LocaleBase=NULL;
        }
        beam68_catalog_close();
    }
    CloseLibrary(GadToolsBase);GadToolsBase=NULL;CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;
    CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;
    replies=CreateMsgPort();if(!replies)return 20;
    replies->mp_Node.ln_Name=(STRPTR)BEAM68_REPLY_PORT;Forbid();AddPort(replies);Permit();
    strcpy(curl,"Builds:WikiQA");strcpy(openurl,"Builds:WikiQA");
    for(scenario=0;scenario<2;scenario++){
        driver_done=driver_failed=0;mode_file(scenario?"fail":"slow");DeleteFile((STRPTR)"T:wiki-qa-started");
        driver=CreateNewProcTags(NP_Entry,(ULONG)drive_summary,NP_Name,(ULONG)"Beam68 Wiki QA driver",NP_StackSize,16384UL,TAG_DONE);
        if(!driver){check_flow(0,"Start summary controller");break;}
        ok=summary(5,args,1980,1)==0;
        for(i=0;i<600;i++){int alive;Forbid();alive=FindTask((STRPTR)"Beam68 Wiki QA driver")== (struct Task *)driver;Permit();if(!alive)break;Delay(1);}
        check_flow(ok && driver_done && !driver_failed && i<600,scenario?"Narrow summary copies full text/link, wraps attribution, retries connection failures and reports browser completion":"Summary opens during loading and Cancel stops the pending download");
        check_flow(!command_job.worker && !temporary[0] && !directory[0],"Closing summary joins its command and removes temporary files");
        {struct Message *m;while((m=GetMsg(replies)))FreeVec(m);}
    }
    {
        char agent[160],expected[100];FILE *f=fopen("T:wiki-qa-agent","r");agent[0]=0;if(f){fgets(agent,sizeof(agent),f);fclose(f);}
        snprintf(expected,sizeof(expected),"Beam68Wikipedia/%s ",beam_plugin_version);
        check_flow(strstr(agent,expected)!=NULL,"Downloader identity matches the generated independent plugin version");
    }
    Forbid();RemPort(replies);Permit();DeleteMsgPort(replies);
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    SetDefaultPubScreen((STRPTR)"Workbench");PubScreenStatus(screen,PSNF_PRIVATE);CloseScreen(screen);
    CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;
    puts(failures?"Wikipedia flow QA: FAIL":"Wikipedia flow QA: PASS");return failures?20:0;
}
int main(int argc,char **argv){return beam_run_with_stack(65536UL,flow_main,argc,argv);}
