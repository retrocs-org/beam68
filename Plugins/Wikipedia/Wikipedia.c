#include <exec/types.h>
#include <exec/ports.h>
#include <clib/alib_protos.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <errno.h>
#include <libraries/gadtools.h>
#include <graphics/text.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/gadtools.h>
#include <proto/graphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "beam68plugin.h"
#include "plugin_common.h"
#include "plugin_locale.h"
#include "clip.h"
#include "wikipedia_status.h"
extern const char beam_plugin_version[];
#include "wikipedia.h"
#include "launcher_ui.h"
#include "control.h"
#include "stack_guard.h"
#include "command_job.h"
#include "browser_handoff.h"
struct IntuitionBase *IntuitionBase;
struct Library *GadToolsBase;
struct GfxBase *GfxBase;
static struct BeamWikiResults results;
static char language[4]="en",curl[64]="C:curl",openurl[64]="C:OpenURL";
static char input[121],url[1024],command[1600],temporary[240],directory[240];
static char error[121];
static int safe_tool(const char *tool)
{return *tool && strchr(tool,':') && !strpbrk(tool,"\"*`\r\n");}
static void settings(void)
{
    char line[256],*key,*value;BPTR file=Open((STRPTR)"ENVARC:Beam68/Plugins/Wikipedia.cfg",MODE_OLDFILE);
    if(!file)return;
    while(FGets(file,line,sizeof(line))) {
        key=beam_plugin_trim(line);value=strchr(key,'=');if(!value || *key=='#' || *key==';')continue;
        *value++=0;key=beam_plugin_trim(key);value=beam_plugin_trim(value);
        if(beam_ascii_equal(key,"LANGUAGE") && beam_wiki_language(value))beam_plugin_copy(language,value,sizeof(language));
        if(beam_ascii_equal(key,"CURL"))beam_plugin_copy(curl,value,sizeof(curl));
        if(beam_ascii_equal(key,"OPENURL"))beam_plugin_copy(openurl,value,sizeof(openurl));
    }
    Close(file);
}
static struct BeamCommandJob command_job;
static void fetch_cleanup(void)
{
    if(temporary[0])DeleteFile((STRPTR)temporary);
    if(directory[0])DeleteFile((STRPTR)directory);
    temporary[0]=directory[0]=0;
}
static int fetch_start(unsigned long serial)
{
    BPTR lock;int attempt;
    if(command_job.worker)return 0;
    error[0]=0;fetch_cleanup();
    if(!safe_tool(curl)){beam_plugin_copy(error,plugin_str(PLMSG_WIKI_TOOL),sizeof(error));return 0;}
    for(attempt=0;attempt<32;attempt++) {
        sprintf(directory,"T:Beam68Wiki-%lx-%lx-%x",(unsigned long)FindTask(NULL),serial,attempt);
        lock=CreateDir((STRPTR)directory);if(lock){UnLock(lock);break;}
    }
    if(attempt==32){directory[0]=0;beam_plugin_copy(error,plugin_str(PLMSG_WIKI_TEMP),sizeof(error));return 0;}
    beam_plugin_copy(temporary,directory,sizeof(temporary));AddPart(temporary,(STRPTR)"reply.json",sizeof(temporary));
    snprintf(command,sizeof(command),"-fsS --max-time 20 --connect-timeout 10 --max-filesize 65536 --proto =https --tlsv1.2 -A \"Beam68Wikipedia/%s (https://beam68.retrocs.org)\" -o \"%s\" \"%s\"",beam_plugin_version,temporary,url);
    if(strlen(command)+2>sizeof(command_job.arguments))beam_plugin_copy(error,plugin_str(PLMSG_WIKI_LONG),sizeof(error));
    else if(!beam_command_start(&command_job,curl,command))beam_plugin_copy(error,plugin_str(PLMSG_WIKI_START),sizeof(error));
    if(error[0]){fetch_cleanup();return 0;}
    return 1;
}
static int fetch_finish(LONG result)
{
    FILE *file;long size;int ok=0;
    if(command_job.cancelled)beam_plugin_copy(error,plugin_str(PLMSG_WIKI_CANCELLED),sizeof(error));
    else if(result!=0){
        static const int messages[]={PLMSG_WIKI_NETWORK,PLMSG_WIKI_DNS,PLMSG_WIKI_CONNECT,PLMSG_WIKI_TIMEOUT,
            PLMSG_WIKI_TLS,PLMSG_WIKI_CERT,PLMSG_WIKI_HTTP,PLMSG_WIKI_WRITE,PLMSG_WIKI_MEMORY,PLMSG_WIKI_SIZE,PLMSG_WIKI_TOOL};
        beam_plugin_copy(error,plugin_str(messages[beam_wiki_fetch_error(result)]),sizeof(error));
    }
    else {
        file=fopen(temporary,"rb");
        if(file) {
            if(fseek(file,0,SEEK_END)==0 && (size=ftell(file))>0 && size<=65536L && fseek(file,0,SEEK_SET)==0)
                ok=beam_wiki_read(file,&results);
            fclose(file);
        }
        if(!ok)beam_plugin_copy(error,plugin_str(PLMSG_WIKI_RESPONSE),sizeof(error));
    }
    fetch_cleanup();return ok;
}
static int fetch(unsigned long serial)
{
    LONG result;
    if(!fetch_start(serial))return 0;
    while(!beam_command_poll(&command_job,&result)) {
        if(SetSignal(0,0)&SIGBREAKF_CTRL_C)beam_command_cancel(&command_job);
        Delay(1);
    }
    return fetch_finish(result);
}
static int open_article(unsigned long id)
{
    char article[240];
    if(command_job.worker || !safe_tool(openurl) || !beam_wiki_article_url(language,id,article,sizeof(article),0))return 0;
    /* OpenURL maps NEWWIN to the configured browser's new-tab/window command. */
    return beam_command_start_article(&command_job,openurl,article);
}
struct WikiSummaryWindow {
    struct Screen *screen;void *visual;struct TextFont *font;
    struct Gadget *list,*view,*open,*retry,*close;
    struct Window *window;struct List labels;struct Menu *menus;
    int width,height,border,count,visible,scroll;
    char title[144],body[2100],lines[128][100],status[121];struct Node nodes[128];
};
static struct WikiSummaryWindow summary_ui;
static void summary_status(struct WikiSummaryWindow *ui,const char *text)
{
    struct RastPort *rp=ui->window->RPort;
    const char *cursor;int line=0;unsigned int next,n,fit=(unsigned int)(ui->width-24)/8;
    beam_plugin_copy(ui->status,text,sizeof(ui->status));cursor=ui->status;
    SetAPen(rp,0);RectFill(rp,10,ui->height-49,ui->width-10,ui->height-26);SetAPen(rp,1);
    while(*cursor && line<2){n=beam_text_line(cursor,fit,&next);if(!next)break;
        Move(rp,12,ui->height-46+(int)rp->TxBaseline+line*9);if(n)Text(rp,(STRPTR)cursor,n);cursor+=next;line++;}
}
static void summary_progress(struct WikiSummaryWindow *ui,int ticks)
{
    int width=ui->width-24,block=width/5,range=width-block,position=(ticks/2)%(2*range);
    struct RastPort *rp=ui->window->RPort;
    if(position>range)position=2*range-position;
    SetAPen(rp,0);RectFill(rp,12,ui->height-33,ui->width-12,ui->height-29);
    SetAPen(rp,1);RectFill(rp,12+position,ui->height-33,12+position+block,ui->height-29);
}
static void summary_buttons(struct WikiSummaryWindow *ui,int loading,int opening,int ready)
{
    GT_SetGadgetAttrs(ui->open,ui->window,NULL,GA_Disabled,(ULONG)(!ready || loading || opening),TAG_DONE);
    GT_SetGadgetAttrs(ui->retry,ui->window,NULL,GA_Disabled,(ULONG)(loading || opening),TAG_DONE);
    if(ready){OnMenu(ui->window,FULLMENUNUM(0,0,NOSUB));OnMenu(ui->window,FULLMENUNUM(0,1,NOSUB));}
    else{OffMenu(ui->window,FULLMENUNUM(0,0,NOSUB));OffMenu(ui->window,FULLMENUNUM(0,1,NOSUB));}
    if(ui->close->GadgetText){ui->close->GadgetText->IText=(STRPTR)(loading?plugin_str(PLMSG_WIKI_CANCEL):plugin_str(PLMSG_WIKI_CLOSE));RefreshGList(ui->close,ui->window,NULL,1);}
}
static void summary_text(struct WikiSummaryWindow *ui,const char *text)
{
    const char *cursor=text;
    GT_SetGadgetAttrs(ui->view,ui->window,NULL,GTLV_Labels,(ULONG)~0UL,TAG_DONE);
    NewList(&ui->labels);ui->count=ui->scroll=0;memset(ui->nodes,0,sizeof(ui->nodes));
    while(*cursor && ui->count<128) {
        unsigned int next,n=beam_text_line(cursor,(unsigned int)(ui->width-44)/8,&next);
        if(!next)break;
        if(n>=sizeof(ui->lines[0]))n=sizeof(ui->lines[0])-1;
        memcpy(ui->lines[ui->count],cursor,n);ui->lines[ui->count][n]=0;
        ui->nodes[ui->count].ln_Name=ui->lines[ui->count];AddTail(&ui->labels,&ui->nodes[ui->count]);
        cursor+=next;ui->count++;
    }
    GT_SetGadgetAttrs(ui->view,ui->window,NULL,GTLV_Labels,(ULONG)&ui->labels,GTLV_Top,0UL,TAG_DONE);
}
#ifdef BEAM_WIKI_UI_QA
static int wiki_ui_fail_after=-1;
static int wiki_ui_allow(void)
{if(wiki_ui_fail_after==0)return 0;if(wiki_ui_fail_after>0)--wiki_ui_fail_after;return 1;}
#else
#define wiki_ui_allow() 1
#endif
static const char *browser_notice(const struct BeamCommandJob *job,char *text,unsigned int cap)
{
    static const int messages[]={PLMSG_WIKI_SENT,PLMSG_BROWSER_CANCELLED,PLMSG_BROWSER_PENDING,
        PLMSG_BROWSER_CLOSED,PLMSG_BROWSER_TIMEOUT,PLMSG_BROWSER_PROFILE,PLMSG_BROWSER_UNAVAILABLE,
        PLMSG_BROWSER_SENT,PLMSG_BROWSER_REJECTED};
    int id=job->notice_id;
    if(id<0 || id>BEAM_BROWSER_REJECTED)id=0;
    snprintf(text,cap,plugin_str(messages[id]),job->result);return text;
}
static int summary_open(struct WikiSummaryWindow *ui)
{
    struct TextAttr font={(STRPTR)"topaz.font",8,0,0};struct NewGadget ng;struct Gadget *last;
    int button_width,i;const char *buttons[]={plugin_str(PLMSG_WIKI_OPEN_ARTICLE),plugin_str(PLMSG_WIKI_RETRY),plugin_str(PLMSG_WIKI_CANCEL)};
    memset(ui,0,sizeof(*ui));NewList(&ui->labels);
    ui->screen=wiki_ui_allow()?LockPubScreen(NULL):NULL;if(!ui->screen)return 0;
    ui->visual=wiki_ui_allow()?GetVisualInfoA(ui->screen,NULL):NULL;if(!ui->visual)return 0;
    ui->width=(int)ui->screen->Width-12;if(ui->width>720)ui->width=720;if(ui->width<248)return 0;
    ui->border=(int)ui->screen->WBorTop+(int)ui->screen->Font->ta_YSize+8;
    ui->height=(int)ui->screen->Height-(int)ui->screen->BarHeight-4;if(ui->height>360)ui->height=360;
    if(ui->height<ui->border+90)return 0;
    ui->visible=(ui->height-ui->border-54)/8;if(ui->visible<1)ui->visible=1;
    last=wiki_ui_allow()?CreateContext(&ui->list):NULL;if(!last)return 0;
    memset(&ng,0,sizeof(ng));ng.ng_TextAttr=&font;ng.ng_VisualInfo=ui->visual;
    ng.ng_LeftEdge=12;ng.ng_TopEdge=ui->border;ng.ng_Width=ui->width-24;ng.ng_Height=ui->height-ui->border-54;ng.ng_GadgetID=1;
    last=wiki_ui_allow()?CreateGadget(LISTVIEW_KIND,last,&ng,GTLV_Labels,(ULONG)&ui->labels,GTLV_ReadOnly,TRUE,TAG_DONE):NULL;if(!last)return 0;ui->view=last;
    button_width=(ui->width-32)/3;
    for(i=0;i<3;i++) {
        ng.ng_LeftEdge=12+i*(button_width+4);ng.ng_TopEdge=ui->height-22;ng.ng_Width=button_width;ng.ng_Height=17;
        ng.ng_GadgetText=(STRPTR)(i==0 && ui->width<390?plugin_str(PLMSG_WIKI_OPEN):buttons[i]);ng.ng_Flags=PLACETEXT_IN;ng.ng_GadgetID=(UWORD)(i+2);
        last=wiki_ui_allow()?CreateGadget(BUTTON_KIND,last,&ng,TAG_DONE):NULL;if(!last)return 0;
        if(i==0)ui->open=last;else if(i==1)ui->retry=last;else ui->close=last;
    }
    beam_plugin_copy(ui->title,plugin_str(PLMSG_WIKI_TITLE_LOADING),sizeof(ui->title));
    {
        struct NewMenu menu[]={
            {NM_TITLE,(STRPTR)plugin_str(PLMSG_WIKI_COPY),NULL,0,0,NULL},
            {NM_ITEM,(STRPTR)plugin_str(PLMSG_WIKI_COPY_SUMMARY),(STRPTR)"C",0,0,NULL},
            {NM_ITEM,(STRPTR)plugin_str(PLMSG_WIKI_COPY_LINK),(STRPTR)"L",0,0,NULL},
            {NM_END,NULL,NULL,0,0,NULL}};
        ui->menus=wiki_ui_allow()?CreateMenusA(menu,NULL):NULL;
        if(!ui->menus || !LayoutMenus(ui->menus,ui->visual,GTMN_NewLookMenus,TRUE,TAG_DONE))return 0;
    }
    if(!wiki_ui_allow())return 0;
    ui->window=OpenWindowTags(NULL,WA_PubScreen,(ULONG)ui->screen,WA_Title,(ULONG)ui->title,
        WA_Left,(ULONG)(((int)ui->screen->Width-ui->width)/2),WA_Top,(ULONG)((int)ui->screen->BarHeight+2),
        WA_Width,(ULONG)ui->width,WA_Height,(ULONG)ui->height,WA_Gadgets,(ULONG)ui->list,
        WA_DragBar,TRUE,WA_CloseGadget,TRUE,WA_Activate,TRUE,WA_SmartRefresh,TRUE,
        WA_IDCMP,IDCMP_CLOSEWINDOW|LISTVIEWIDCMP|IDCMP_REFRESHWINDOW|IDCMP_RAWKEY|IDCMP_MENUPICK,TAG_DONE);
    if(!ui->window)return 0;
    if(!SetMenuStrip(ui->window,ui->menus))return 0;
    if(!wiki_ui_allow())return 0;
    ui->font=OpenFont(&font);if(ui->font)SetFont(ui->window->RPort,ui->font);
    GT_RefreshWindow(ui->window,NULL);summary_buttons(ui,1,0,0);
    summary_text(ui,plugin_str(PLMSG_WIKI_LOADING_BODY));summary_status(ui,plugin_str(PLMSG_WIKI_LOADING));return 1;
}
static void summary_close(struct WikiSummaryWindow *ui)
{
    if(ui->window){ClearMenuStrip(ui->window);CloseWindow(ui->window);}
    if(ui->menus)FreeMenus(ui->menus);
    if(ui->list)FreeGadgets(ui->list);
    if(ui->font)CloseFont(ui->font);
    if(ui->visual)FreeVisualInfo(ui->visual);
    if(ui->screen)UnlockPubScreen(NULL,ui->screen);
    memset(ui,0,sizeof(*ui));
}
static int summary(int argc,char **argv,unsigned long id,unsigned long serial)
{
    struct MsgPort *guard=NULL,*existing;struct WikiSummaryWindow *ui=&summary_ui;
    struct IntuiMessage *message;int done=0,ack=0,closing=0,phase=0,ready=0,ticks=0,cooldown=0;LONG result;
    char article[240];
    if(!beam_wiki_article_url(language,id,url,sizeof(url),1))return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_INVALID));
    guard=CreateMsgPort();if(!guard)return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_OOM));
    guard->mp_Node.ln_Name=(STRPTR)"BEAM68_WIKIPEDIA_SUMMARY";
    Forbid();existing=FindPort(guard->mp_Node.ln_Name);if(!existing)AddPort(guard);Permit();
    if(existing){DeleteMsgPort(guard);return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_ALREADY));}
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",37);GadToolsBase=OpenLibrary("gadtools.library",39);
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    if(!IntuitionBase || !GadToolsBase || !GfxBase || !summary_open(ui))goto cleanup;
    if(beam_plugin_text(argc,argv,plugin_str(PLMSG_WIKI_ACK))!=0)goto cleanup;
    ack=1;beam_control_plugin_handoff(serial);
    if(fetch_start(serial))phase=1;
    else{summary_text(ui,error);summary_status(ui,plugin_str(PLMSG_WIKI_START_FAILED));summary_buttons(ui,0,0,0);}
    while(!done) {
        if(command_job.worker || cooldown){Delay(1);ticks++;}else WaitPort(ui->window->UserPort);
        while((message=GT_GetIMsg(ui->window->UserPort))) {
            ULONG cls=message->Class;UWORD code=message->Code;
            struct Gadget *gadget=(struct Gadget *)message->IAddress;UWORD gid=cls==IDCMP_GADGETUP && gadget?gadget->GadgetID:0;
            if(cls==IDCMP_MENUPICK && code!=MENUNULL && MENUNUM(code)==0){
                if(ITEMNUM(code)==0)gid=5;else if(ITEMNUM(code)==1)gid=6;
            }
            GT_ReplyIMsg(message);
            if(cls==IDCMP_CLOSEWINDOW || gid==4 || (cls==IDCMP_RAWKEY && code==0x45)){
                closing=1;if(command_job.worker){beam_command_cancel(&command_job);summary_status(ui,plugin_str(PLMSG_WIKI_CANCELLING));}else done=1;
            }else if(closing)continue;
            else if(cls==IDCMP_REFRESHWINDOW){GT_BeginRefresh(ui->window);GT_EndRefresh(ui->window,TRUE);summary_status(ui,ui->status);}
            else if(cls==IDCMP_RAWKEY && (code==0x4c || code==0x4d)){
                ui->scroll+=code==0x4c?-1:1;if(ui->scroll>ui->count-ui->visible)ui->scroll=ui->count-ui->visible;if(ui->scroll<0)ui->scroll=0;
                GT_SetGadgetAttrs(ui->view,ui->window,NULL,GTLV_Top,(ULONG)ui->scroll,TAG_DONE);
            }else if(gid==3 && !command_job.worker && !cooldown){
                if(fetch_start(++serial)){phase=1;ready=0;beam_plugin_copy(ui->title,plugin_str(PLMSG_WIKI_TITLE_LOADING),sizeof(ui->title));SetWindowTitles(ui->window,(STRPTR)ui->title,(STRPTR)~0UL);summary_text(ui,plugin_str(PLMSG_WIKI_LOADING_BODY));summary_status(ui,plugin_str(PLMSG_WIKI_LOADING));summary_buttons(ui,1,0,0);}
                else summary_status(ui,error);
            }else if((gid==5 || gid==6) && ready){
                int copied;
                if(gid==6){beam_wiki_article_url(language,id,article,sizeof(article),0);copied=beam_clip_write(article);}
                else copied=beam_clip_write(ui->body);
                summary_status(ui,plugin_str(copied?(gid==5?PLMSG_WIKI_COPIED_SUMMARY:PLMSG_WIKI_COPIED_LINK):PLMSG_WIKI_COPY_FAILED));
            }else if(gid==2 && ready && !command_job.worker && !cooldown){
                if(open_article(id)){phase=2;summary_status(ui,plugin_str(PLMSG_WIKI_OPENING));summary_buttons(ui,0,1,ready);}
                else summary_status(ui,plugin_str(PLMSG_WIKI_OPENER));
            }
        }
        if(beam_command_poll(&command_job,&result)) {
            if(closing){fetch_cleanup();done=1;continue;}
            if(phase==1){
                ready=fetch_finish(result) && results.count>0 && results.pages[0].extract[0];
                if(ready){
                    beam_wiki_article_url(language,id,article,sizeof(article),0);
                    snprintf(ui->body,sizeof(ui->body),plugin_str(PLMSG_WIKI_ATTRIBUTION),results.pages[0].title,results.pages[0].extract,article);
                    snprintf(ui->title,sizeof(ui->title),"Wikipedia - %.120s",results.pages[0].title);SetWindowTitles(ui->window,(STRPTR)ui->title,(STRPTR)~0UL);
                    summary_text(ui,ui->body);summary_status(ui,plugin_str(PLMSG_WIKI_LOADED));
                }else{summary_text(ui,error[0]?error:plugin_str(PLMSG_WIKI_NO_SUMMARY));summary_status(ui,plugin_str(PLMSG_WIKI_FAILED));}
                summary_buttons(ui,0,0,ready);
            }else if(phase==2){
                if(result==0){summary_status(ui,browser_notice(&command_job,error,sizeof(error)));cooldown=100;}
                else{snprintf(error,sizeof(error),plugin_str(PLMSG_WIKI_BROWSER_FAILED),result);if(command_job.notice_id)browser_notice(&command_job,error,sizeof(error));summary_status(ui,error);summary_buttons(ui,0,0,ready);}
            }
            phase=0;
        }
        if(cooldown && --cooldown==0)summary_buttons(ui,0,0,ready);
        if(phase==1 && !closing && ticks%10==0)summary_progress(ui,ticks);
    }
cleanup:
    beam_command_close(&command_job);beam_browser_cleanup();fetch_cleanup();summary_close(ui);
    if(GadToolsBase){CloseLibrary(GadToolsBase);GadToolsBase=NULL;}
    if(GfxBase){CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;}
    if(IntuitionBase){CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;}
    Forbid();RemPort(guard);Permit();DeleteMsgPort(guard);
    return ack?0:beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_OPEN_FAILED));
}

static int run(int argc,char **argv)
{
    char *query,*p,*end;unsigned long serial,id;int i;
    if(!beam_plugin_input(argc,argv,input,sizeof(input)))return 20;
    settings();serial=strtoul(argv[4],NULL,10);query=beam_plugin_trim(input);
    if(beam_ascii_prefix(query,"article ")) {
        query=beam_plugin_trim(query+8);p=strpbrk(query," \t");
        if(p){*p++=0;if(!beam_wiki_language(query))return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_LANGUAGE));beam_plugin_copy(language,query,sizeof(language));query=beam_plugin_trim(p);}
        if(!*query || *query<'0' || *query>'9')return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_NUMBER));
        errno=0;id=strtoul(query,&end,10);if(errno || *end || !id || id>0xffffffffUL)return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_NUMBER));
        return summary(argc,argv,id,serial);
    }
    if(beam_ascii_prefix(query,"search "))query=beam_plugin_trim(query+7);
    if(!*query)return beam_plugin_text(argc,argv,plugin_str(PLMSG_WIKI_USAGE));
    if(!beam_wiki_search_url(language,query,url,sizeof(url)))return beam_plugin_error(argc,argv,plugin_str(PLMSG_WIKI_SEARCH_INVALID));
    if(!fetch(serial))return beam_plugin_error(argc,argv,error);
    if(!results.count)return beam_plugin_text(argc,argv,plugin_str(PLMSG_WIKI_NO_RESULTS));
    beam68_rows_begin();
    for(i=0;i<results.count;i++) {
        sprintf(command,"wiki:article %s %lu",language,results.pages[i].id);
        beam68_row(BEAM68_ROW_QUERY,results.pages[i].title,command);
    }
    return beam68_rows_send(argc,argv,0);
}
int main(int argc,char **argv){return beam_run_with_stack(32768UL,run,argc,argv);}
