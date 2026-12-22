/* Test-only build: exercise the real renderer and event handler in a disposable guest. */
#define main beam68_production_main
#include "../../src/main.c"
#undef main
#include "qa_window_driver.h"
#include "../../src/aminotis_sdk/aminotis_wire.h"
#include <stdio.h>
#include <proto/locale.h>
#include <clib/alib_protos.h>
extern struct LocaleBase *LocaleBase;
static int failures;
static void search_features_qa(void);
static void fresh_cache_refresh_qa(void);
static UWORD qa_qualifier;
static void check_ui(int ok,const char *name)
{printf("%s: %s\n",ok?"PASS":"FAIL",name);fflush(stdout);if(!ok)++failures;}
static void send_ui(ULONG cls,UWORD code,int x,int y)
{
    struct IntuiMessage message;struct MsgPort *reply=CreateMsgPort();
    if(!reply){++failures;return;}
    memset(&message,0,sizeof(message));message.ExecMessage.mn_ReplyPort=reply;
    message.ExecMessage.mn_Length=sizeof(message);message.Class=cls;message.Code=code;
    message.Qualifier=qa_qualifier;
    message.MouseX=(WORD)x;message.MouseY=(WORD)y;message.IDCMPWindow=window;
    PutMsg(window->UserPort,(struct Message *)&message);handle_window_messages();
    GetMsg(reply);DeleteMsgPort(reply);
}
static void qa_plugin_rows(int omit_selected)
{
    struct Beam68ReplyMessage *message=AllocVec(sizeof(*message),MEMF_PUBLIC|MEMF_CLEAR);
    check_ui(message!=NULL,"Allocate synthetic plugin reply");if(!message)return;
    ++plugin_serial;beam_requests_reserve(&plugin_requests,plugin_serial,0);
    beam_job_begin_timeout(&plugin_job,5);GetSysTime(&plugin_started);
    strcpy(plugin_original_query,query);strcpy(plugin_active_name,"Selection QA");
    strcpy(plugin_active_manifest,"T:SelectionQA.plugin");plugin_file_reply=0;preview_job=omit_selected==2;
    message->message.mn_Length=sizeof(*message);message->magic=BEAM68_REPLY_MAGIC;
    message->version=BEAM68_REPLY_VERSION;message->serial=plugin_serial;message->count=omit_selected?1:2;
    message->rows[0].kind=BEAM68_ROW_QUERY;
    strcpy(message->rows[0].text,omit_selected?"Alpha":"Beta changed");
    strcpy(message->rows[0].value,omit_selected?"app:Alpha":"app:Beta");
    if(!omit_selected){message->rows[1].kind=BEAM68_ROW_QUERY;strcpy(message->rows[1].text,"Alpha");strcpy(message->rows[1].value,"app:Alpha");}
    if(omit_selected>=2){message->rows[0].kind=BEAM68_ROW_TEXT;message->rows[0].value[0]=0;strcpy(message->rows[0].text,omit_selected==2?"Preview only":"No matches");}
    PutMsg(reply_port,(struct Message *)message);drain_replies();
}

static void qa_late_reply(unsigned long serial)
{
    struct Beam68ReplyMessage *message=AllocVec(sizeof(*message),MEMF_PUBLIC|MEMF_CLEAR);
    check_ui(message!=NULL,"Allocate delayed native reply");if(!message)return;
    message->message.mn_Length=sizeof(*message);message->magic=BEAM68_REPLY_MAGIC;
    message->version=BEAM68_REPLY_VERSION;message->serial=serial;message->count=1;
    message->rows[0].kind=BEAM68_ROW_TEXT;strcpy(message->rows[0].text,"Obsolete reply");
    PutMsg(reply_port,(struct Message *)message);drain_replies();
}
static void qa_request_lifecycle(void)
{
    int i,slot;unsigned long old,current;struct Window *saved_window=window;
    memset(&plugin_requests,0,sizeof(plugin_requests));memset(plugin_request_file,0,sizeof(plugin_request_file));
    rows_active=0;strcpy(query,"new query");strcpy(status,"Keep current feedback");
    old=++plugin_serial;beam_requests_reserve(&plugin_requests,old,0);
    beam_job_begin(&plugin_job);plugin_cancel();
    current=++plugin_serial;beam_requests_reserve(&plugin_requests,current,0);
    strcpy(plugin_original_query,query);beam_job_begin(&plugin_job);GetSysTime(&plugin_started);
    strcpy(status,"Keep current feedback");qa_late_reply(old);
    check_ui(plugin_job.active && !rows_active && !strcmp(status,"Keep current feedback") &&
        beam_requests_count(&plugin_requests)==1,"Late cancelled reply releases only its slot and cannot replace newer results");
    window=NULL;qa_late_reply(current);window=saved_window;
    check_ui(!rows_active && !strcmp(status,"Keep current feedback") && !beam_requests_count(&plugin_requests),
        "Hidden-window reply is discarded while completed capacity is recovered");
    plugin_abandon();
    old=++plugin_serial;beam_requests_reserve(&plugin_requests,old,0);
    strcpy(query,"original");strcpy(plugin_original_query,query);beam_job_begin(&plugin_job);GetSysTime(&plugin_started);
    strcpy(query,"other");schedule_preview();strcpy(query,"original");schedule_preview();
    strcpy(status,"Keep current feedback");qa_late_reply(old);
    check_ui(!plugin_job.active && !rows_active && !strcmp(status,"Keep current feedback"),
        "Queued away-and-back edits cannot revive a stale reply for identical query text");
    for(i=0;i<BEAM_PLUGIN_REQUEST_LIMIT;i++)beam_requests_reserve(&plugin_requests,++plugin_serial,0);
    check_ui(!beam_requests_can_start(&plugin_requests,0),"Detached work stays bounded rather than being expired while still running");
    for(i=0;i<BEAM_PLUGIN_REQUEST_LIMIT;i++)qa_late_reply(plugin_requests.serial[i]);
    check_ui(!beam_requests_count(&plugin_requests),"All detached native completions recover request capacity");
    for(i=0;i<12;i++) {
        BPTR file;char part[BEAM_MAX_PATH+6];
        old=++plugin_serial;slot=beam_requests_reserve(&plugin_requests,old,0);
        check_ui(slot>=0,"Repeated cancelled file request can reserve a slot");if(slot<0)break;
        plugin_request_file[slot]=1;sprintf(plugin_request_path[slot],"T:Beam68RetiredQA-%d",i);
        beam_copy(part,plugin_request_path[slot],BEAM_MAX_PATH);strcat(part,".part");
        file=Open(part,MODE_NEWFILE);if(file){FPuts(file,"Writer in progress");Close(file);}
        window=NULL;plugin_retired_poll();window=saved_window;
        check_ui(beam_requests_count(&plugin_requests)==1,"Unpublished file reply is not deleted or prematurely released");
        file=Open(plugin_request_path[slot],MODE_NEWFILE);if(file){FPuts(file,"TEXT=Finished\n");Close(file);}
        window=NULL;plugin_retired_poll();window=saved_window;
        {BPTR lock=Lock(part,ACCESS_READ);check_ui(!lock && !beam_requests_count(&plugin_requests),"Late atomic reply and leftover part are cleaned without leaking slots");if(lock)UnLock(lock);}
    }
    plugin_health_flush_ticks=0;rows_active=0;plugin_row_count=0;selection_lost=0;
}

static void query_header_qa(const char *sample)
{
    UBYTE reference[256*32];
    int mode,x,y,width,height,reference_y,xx,yy,ok;
    int saved_compact=compact_active,saved_spacing=cfg.row_spacing;
    for(mode=0;mode<2;mode++) {
        compact_active=mode;cfg.row_spacing=2;
        strcpy(query,sample);query_cursor=(int)strlen(query);search_items();render();
        x=query_input_left(window->RPort,window->Width-window->BorderLeft-window->BorderRight);y=window->BorderTop+6;
        width=(int)TextLength(window->RPort,(STRPTR)query,strlen(query));height=window->RPort->TxHeight;
        if(width>256 || height>32){check_ui(0,"Native query glyph fixture fits capture bounds");break;}
        reference_y=result_top()+height+4;
        SetAPen(window->RPort,palette.background);
        RectFill(window->RPort,x,reference_y,x+width-1,reference_y+height-1);
        SetAPen(window->RPort,palette.text);
        draw_text(window->RPort,x,reference_y+(int)window->RPort->TxBaseline,query,width);
        for(yy=0;yy<height;yy++)for(xx=0;xx<width;xx++)
            reference[yy*width+xx]=(UBYTE)ReadPixel(window->RPort,x+xx,reference_y+yy);
        render_parts(BEAM_RENDER_HEADER);render_parts(BEAM_RENDER_BODY);ok=1;
        for(yy=0;yy<height;yy++)for(xx=0;xx<width;xx++)
            if(reference[yy*width+xx]!=(UBYTE)ReadPixel(window->RPort,x+xx,y+yy))ok=0;
        check_ui(ok,mode?"Compact query preserves every descender pixel through header/body redraws":
            "Minimum row spacing preserves every query glyph pixel below the baseline");
        check_ui(window->BorderTop+query_header_height()-1>y+height,
            "Query caret and descenders have clear padding above the separator");
    }
    compact_active=saved_compact;cfg.row_spacing=saved_spacing;
}

static void query_font_matrix_qa(void)
{
    static const char *names[]={"topaz.font","helvetica.font"};
    static const UWORD sizes[]={9,15};
    struct TextFont *saved=window->RPort->Font,*font;int i,narrow,width,left,available;
    struct TextAttr attr;char translated[2][80];int language;
    static const char *languages[]={"deutsch","svenska"};
    LocaleBase=(struct LocaleBase *)OpenLibrary("locale.library",38);
    check_ui(LocaleBase!=NULL,"Open native catalog library");
    for(language=0;language<2;language++){
        struct Catalog *c=NULL;char path[160];
        struct TagItem tags[]={{OC_Language,(ULONG)languages[language]},{TAG_DONE,0}};
        snprintf(path,sizeof(path),"Builds:Beam68/catalogs/%s/Beam68.catalog",languages[language]);
        if(LocaleBase)c=OpenCatalogA(NULL,(STRPTR)path,tags);
        check_ui(c!=NULL,"Load shipped German/Swedish launcher catalog for font checks");
        snprintf(translated[language],sizeof(translated[language]),"%s gypq",c?(char *)GetCatalogStr(c,MSG_CATEGORY_APPS,(STRPTR)"Apps"):"Apps");
        if(c)CloseCatalog(c);
    }
    if(LocaleBase){CloseLibrary((struct Library *)LocaleBase);LocaleBase=NULL;}
    DiskfontBase=OpenLibrary("diskfont.library",36);
    check_ui(DiskfontBase!=NULL,"Open native font loader for the layout matrix");
    if(!DiskfontBase)return;
    for(i=0;i<2;i++){
        memset(&attr,0,sizeof(attr));attr.ta_Name=(STRPTR)names[i];attr.ta_YSize=sizes[i];font=OpenDiskFont(&attr);
        check_ui(font && font->tf_YSize==sizes[i],i?"Open proportional Helvetica 15":"Open larger Topaz 9");
        if(!font)continue;
        printf("FONT name=%s height=%u proportional=%d\n",names[i],font->tf_YSize,(font->tf_Flags&FPF_PROPORTIONAL)!=0);
        SetFont(window->RPort,font);
        for(narrow=0;narrow<2;narrow++){
            SizeWindow(window,(narrow?320:620)-window->Width,0);Delay(3);
            for(language=0;language<2;language++)query_header_qa(translated[language]);
            query_header_qa("S\366k gypq \344\366\345");
            memset(query,'W',sizeof(query)-1);query[sizeof(query)-1]=0;query_cursor=(int)strlen(query);query_view_start=0;search_items();render();
            width=window->Width-window->BorderLeft-window->BorderRight;left=query_input_left(window->RPort,width);
            available=window->Width-window->BorderRight-left-12;
            check_ui(left>=window->BorderLeft+8+TextLength(window->RPort,(STRPTR)query_prompt(window->RPort,width),strlen(query_prompt(window->RPort,width)))+8,
                "Font-measured prompt leaves a clear gap before the query");
            check_ui(query_view_start>0 && TextLength(window->RPort,(STRPTR)(query+query_view_start),query_cursor-query_view_start)<=available-6,
                "Long query keeps its caret inside the resized input field");
            query_cursor=0;render_parts(BEAM_RENDER_HEADER);
            check_ui(query_view_start==0,"Moving the caret back reveals the beginning after resize");
        }
        SetFont(window->RPort,saved);CloseFont(font);
    }
    SizeWindow(window,620-window->Width,0);Delay(3);query_view_start=0;
    CloseLibrary(DiskfontBase);DiskfontBase=NULL;
}

static void screen_ui(int height,int compact)
{
    struct Screen *test_screen;
    int lh,top,bottom,stride;
    test_screen=OpenScreenTags(NULL,SA_Width,640,SA_Height,(ULONG)height,SA_Depth,3,
        SA_DisplayID,height>256?0x8004UL:0x8000UL,SA_Type,CUSTOMSCREEN,TAG_DONE);
    check_ui(test_screen!=NULL,"Open native test screen");if(!test_screen)return;
    window=OpenWindowTags(NULL,WA_CustomScreen,(ULONG)test_screen,WA_Left,4UL,WA_Top,18UL,
        WA_Width,620UL,WA_Height,(ULONG)(height-30),WA_DragBar,TRUE,
        WA_IDCMP,IDCMP_RAWKEY|IDCMP_VANILLAKEY|IDCMP_MOUSEBUTTONS,TAG_DONE);
    check_ui(window!=NULL,"Open native launcher window");if(!window){CloseScreen(test_screen);return;}
    compact_active=compact;palette.text=1;palette.background=0;palette.fill=3;
    palette.fill_text=2;palette.shadow=1;cfg.icon_preview=0;cfg.detailed_rows=1;
    query_header_qa("Amiga gypq");
    if(height>=400)query_font_matrix_qa();
    strcpy(query,"Editor");query_cursor=6;search_items();render();
    check_ui(result_count==2,"Initial query has app and file matches");
    {char suggested[121];
     choose_category(1);strcpy(query,"app:eD");query_cursor=6;search_items();
     check_ui(inline_suggestion(suggested,sizeof(suggested)) && !strcmp(suggested,"app:eDitor"),"Inline completion preserves scope and typed case");
     qa_qualifier=IEQUALIFIER_CONTROL;send_ui(IDCMP_RAWKEY,RAW_RIGHT,0,0);qa_qualifier=0;
     check_ui(!strcmp(query,"app:eDitor") && query_cursor==(int)strlen(query),"Ctrl+Right explicitly accepts local suggestion");
     check_ui(!inline_suggestion(suggested,sizeof(suggested)),"Complete names do not suggest duplicate text");
     strcpy(query,"Editor");query_cursor=6;search_items();render();}

    lh=launcher_lineheight(window->RPort);top=result_top();
    bottom=window->Height-window->BorderBottom-lh-8;stride=result_stride();
    check_ui(beam_result_rows(top,stride,bottom,result_count)>=1,"Result rows fit above footer");
    check_ui(detailed_results()==!compact,"Detailed rows and compact fallback");
    check_ui(beam_hit_result(top+stride+1,top,stride,bottom,2)==1,"Second row hit uses rendered stride");
    send_ui(IDCMP_MOUSEBUTTONS,SELECTDOWN,window->BorderLeft+6+(window->Width-window->BorderLeft-window->BorderRight-12)/5+4,
        window->BorderTop+query_header_height()+4);
    check_ui(!strcmp(query,"app:Editor") && result_count==1 && items[results[0]].kind==BEAM_ITEM_WORKBENCH,"Apps category filters without losing query");
    send_ui(IDCMP_RAWKEY,RAW_TAB,0,0);
    check_ui(action_menu && action_count>=4,"Tab opens applicable action menu");
    send_ui(IDCMP_VANILLAKEY,9,0,0);
    check_ui(action_menu && action_choice==0,"Vanilla Tab does not select an action twice");
    send_ui(IDCMP_RAWKEY,RAW_DOWN,0,0);
    check_ui(action_menu && action_choice==1,"Arrow navigates action menu");
    send_ui(IDCMP_RAWKEY,RAW_ESCAPE,0,0);send_ui(IDCMP_VANILLAKEY,27,0,0);
    check_ui(window!=NULL && !action_menu,"Escape closes only menu, retaining launcher");
    send_ui(IDCMP_RAWKEY,RAW_TAB,0,0);send_ui(IDCMP_RAWKEY,RAW_DOWN,0,0);
    send_ui(IDCMP_VANILLAKEY,13,0,0);
    check_ui(!action_menu && args_item>=0,"Enter chooses Run with arguments without launching");
    send_ui(IDCMP_RAWKEY,RAW_ESCAPE,0,0);
    check_ui(args_item<0 && window!=NULL,"Escape leaves argument entry safely");
    choose_category(0);strcpy(query,"Editor");query_cursor=6;search_items();
    send_ui(IDCMP_MOUSEBUTTONS,MENUDOWN,0,0);
    check_ui(action_menu,"Right-click exposes result actions");
    action_menu=0;choose_category(2);
    check_ui(result_count==1 && items[results[0]].kind==BEAM_ITEM_FILE,"Files category filters results");
    check_ui(open_action_menu() && action_count==(compact?8:9),"Files include Open with and exclusion, omitting executable-only actions");
    action_menu=0;choose_category(1);cfg.shell_commands=0;
    check_ui(open_action_menu(),"Open menu with shell commands disabled");
    {int i,found=0;for(i=0;i<action_count;i++)if(action_choices[i]==BEAM_ACTION_ARGS)found=1;
     check_ui(!found,"Disabled shell commands remove argument action");}
    cfg.shell_commands=1;action_menu=0;cfg.detailed_rows=0;render();check_ui(!detailed_results(),"Compact row preference honored");
    {char first[80],second[100],converted[80];int old_top=result_top(),old_count=item_count;
     cfg.plugin_file_count=1;strcpy(plugin_routes[0].name,"Aminet Browser");
     strcpy(plugin_routes[0].prefix,"aminet:");plugin_routes[0].trigger=']';
     plugin_state[0]=BEAM_PLUGIN_DISABLED;strcpy(query,"aminet:search editor");
     search_items();render();
     check_ui(!result_count && unavailable_plugin_query(first,sizeof(first),second,sizeof(second)),"Disabled plugin has its own empty state");
     check_ui(strstr(first,"disabled") && strstr(second,"F5"),"Disabled route explains how to enable plugin");
     cfg.plugin_file_count=0;memset(plugin_routes,0,sizeof(plugin_routes));
     strcpy(query,"Editor");search_items();scan_active=1;scan_root=0;scan_roots=1;scan_count=17;
     render();check_ui(result_top()>old_top,"Indexing banner reserves result space");
     send_ui(IDCMP_MOUSEBUTTONS,SELECTDOWN,20,result_top()-2);
     check_ui(!scan_active && item_count==old_count,"Index banner cancels without removing results");
     check_ui(beam_calc_result("90 min to h",converted,sizeof(converted)) && !strcmp(converted,"1.5 h"),"Unit conversion on 68000 target");
     check_ui(beam_calc_result("1 GiB to B",converted,sizeof(converted)) && !strcmp(converted,"1073741824 B"),"Large byte conversion without FPU");
    }
    {char removed[BEAM_MAX_PATH];
     strcpy(query,"Editor");query_cursor=6;selection_is_item=selection_lost=0;search_items();
     selected=0;render();beam_copy(removed,items[results[selected]].path,sizeof(removed));
     beam_index_remove(&beam_index,removed,results,(unsigned int)result_count);++index_generation;
     search_pending=1;render();
     check_ui(selection_lost,"Disappeared indexed target is not silently replaced");
     launch_selected();check_ui(window && selection_lost,"Enter cannot launch the replacement target");
     send_ui(IDCMP_RAWKEY,RAW_DOWN,0,0);check_ui(!selection_lost,"Explicit navigation acknowledges the new selection");
     index_add(removed,strstr(removed,".txt")?BEAM_ITEM_FILE:BEAM_ITEM_WORKBENCH,BEAM_ROOT_NONE);
     selection_is_item=selection_lost=0;
    }
    {reply_port=CreateMsgPort();check_ui(reply_port!=NULL,"Create isolated plugin reply port");
     if(reply_port){
       strcpy(query,"selectionqa:");selection_is_item=selection_lost=0;rows_active=1;plugin_row_count=2;
       plugin_rows[0].kind=plugin_rows[1].kind=BEAM68_ROW_QUERY;
       strcpy(plugin_rows[0].text,"Alpha");strcpy(plugin_rows[0].value,"app:Alpha");
       strcpy(plugin_rows[1].text,"Beta");strcpy(plugin_rows[1].value,"app:Beta");
       search_items();selected=1;qa_plugin_rows(0);
       check_ui(!selection_lost && selected==0 && !strcmp(plugin_rows[results[selected]].value,"app:Beta"),"Plugin reorder and changed label retain target identity");
       qa_plugin_rows(2);check_ui(rows_active && !strcmp(plugin_rows[results[selected]].value,"app:Beta"),"Preview replies cannot overwrite actionable result rows");
       qa_plugin_rows(1);check_ui(selection_lost,"Disappeared plugin row requires a new selection");
       launch_selected();check_ui(!strcmp(query,"selectionqa:"),"Enter does not execute a replacement plugin row");
       qa_plugin_rows(3);check_ui(!rows_active && !strcmp(plugin_feedback,"No matches"),"Single text reply replaces rows and renders its feedback");
       qa_request_lifecycle();
       rows_active=0;plugin_row_count=0;selection_lost=selection_is_item=plugin_selection_valid=0;
       DeleteMsgPort(reply_port);reply_port=NULL;plugin_health_flush_ticks=0;
     }}
    search_features_qa();
    if(!compact)fresh_cache_refresh_qa();
    CloseWindow(window);window=NULL;CloseScreen(test_screen);
}
static int qa_write_file(const char *path)
{
    BPTR file=Open((STRPTR)path,MODE_NEWFILE);if(!file)return 0;
    FPuts(file,"QA fixture\n");Close(file);return 1;
}
static void qa_finish_scan(void)
{
    int steps=0;while(scan_active && steps++<1000)scan_step();
    check_ui(!scan_active,"Incremental scan finishes within bounded steps");
}
static void qa_incremental_index(void)
{
    char root[100],a[120],b[120],nested[140],old[160],fresh[160],keep[160],other[160],more[180];
    BPTR lock=0;int i,before,kept;struct BeamSubWatch *watch=NULL;
    for(i=0;i<100;i++){sprintf(root,"T:Beam68IncrementalQA%02d",i);lock=CreateDir(root);if(lock)break;}
    check_ui(lock!=0,"Create private incremental fixture");if(!lock)return;UnLock(lock);
    sprintf(a,"%s/A",root);sprintf(b,"%s/B",root);sprintf(nested,"%s/B/Nested",root);
    lock=CreateDir(a);if(lock)UnLock(lock);lock=CreateDir(b);if(lock)UnLock(lock);lock=CreateDir(nested);if(lock)UnLock(lock);
    sprintf(old,"%s/old.txt",a);sprintf(fresh,"%s/new.txt",a);sprintf(keep,"%s/keep.txt",b);
    sprintf(other,"%s/other.txt",b);sprintf(more,"%s/more.txt",nested);
    check_ui(qa_write_file(old)&&qa_write_file(keep)&&qa_write_file(other)&&qa_write_file(more),"Write sibling subtree fixtures");
    beam_index_free(&beam_index);check_ui(beam_index_init(&beam_index,128),"Allocate fixture index");
    beam_config_defaults(&cfg);cfg.max_items=128;cfg.dir_count=1;strcpy(cfg.dirs[0],root);
    cfg.plugin_file_count=cfg.disabled_plugin_count=0;cfg.index_files=cfg.index_drawers=1;
    cfg.scan_icons=cfg.scan_executables=cfg.index_rexx=cfg.index_cache=0;cfg.max_depth=-1;
    strcpy(cfg.file_patterns,"*");query[0]=0;selection_lost=selection_is_item=0;result_count=0;
    notify_start();scan_begin(all_roots());qa_finish_scan();before=scan_count;
    kept=beam_index_find(&beam_index,keep);check_ui(kept>=0,"Full fixture scan indexes sibling");
    for(i=0;i<notify_child_count;i++)if(beam_equal(notify_children[i]->path,a))watch=notify_children[i];
    check_ui(watch!=NULL,"Visited subdrawer receives a bounded notification watch");
    if(watch){
        DeleteFile(old);check_ui(qa_write_file(fresh),"Replace a file in one subtree");Delay(5);notify_drain();
        check_ui(watch->pending || notify_pending_roots,"Filesystem change reaches notification queue");
        notify_pending_roots=0;for(i=0;i<notify_child_count;i++)notify_children[i]->pending=0;watch->pending=1;
        check_ui(notify_scan_next() && !scan_full_rebuild,"Queued subdrawer starts a partial scan");
        check_ui(!(items[kept].flags&BEAM_ITEM_FLAG_STALE),"Sibling entries never become stale during subtree scan");
        qa_finish_scan();
        check_ui(scan_count<before,"Subtree update scans fewer entries than a full root walk");
        check_ui(beam_index_find(&beam_index,old)<0 && beam_index_find(&beam_index,fresh)>=0 && beam_index_find(&beam_index,keep)>=0,
            "Partial reconciliation removes old file, adds new file and keeps sibling");
        scan_begin_subtree(watch);scan_cancel();
        check_ui(beam_index_find(&beam_index,fresh)>=0 && beam_index_find(&beam_index,keep)>=0,"Cancelled partial scan retains existing entries");
    }
    check_ui(apply_drawer_exclusion(a,0),"Apply exclusion for this disposable session");
    check_ui(!scan_active && beam_index_find(&beam_index,fresh)<0 && beam_index_find(&beam_index,a)<0 && beam_index_find(&beam_index,keep)>=0,
        "Exclusion immediately prunes the drawer and contents without rescanning siblings");
    {static struct BeamConfig restored;check_ui(beam_config_read(&restored,BEAM_CONFIG_SESSION) && restored.excluded_dir_count==1,
        "Session exclusion is persisted for restart without touching saved settings");}
    {char marker[320],line[320];BPTR output,actual,expected;struct Message *reply=NULL;int ticks;
     DeleteFile("T:Beam68OpenWithQA.txt");wb_reply_port=CreateMsgPort();
     check_ui(wb_reply_port && beam_wb_open_with(wb_reply_port,"Builds:OpenWithReceiver",keep),"Open with starts an explicit tool using WBStartup");
     for(ticks=0;wb_reply_port && ticks<200 && !(reply=GetMsg(wb_reply_port));ticks++)Delay(1);
     check_ui(reply!=NULL,"Explicit tool replies after consuming file argument");if(reply)beam_wb_launch_reply(reply);
     output=Open("T:Beam68OpenWithQA.txt",MODE_OLDFILE);marker[0]=line[0]=0;
     if(output){FGets(output,marker,sizeof(marker));FGets(output,line,sizeof(line));Close(output);}
     {unsigned int n=(unsigned int)strlen(line);while(n && (line[n-1]=='\n'||line[n-1]=='\r'))line[--n]=0;}
     actual=line[0]?Lock(line,ACCESS_READ):0;expected=Lock(keep,ACCESS_READ);
     check_ui(!strncmp(marker,"PASS",4) && actual && expected && SameLock(actual,expected)==LOCK_SAME,
        "Chosen application receives the exact selected file and parent lock");
     if(actual)UnLock(actual);
     if(expected)UnLock(expected);
     check_ui(!beam_wb_open_with(wb_reply_port,"Builds:MissingApplication",keep) && !beam_wb_launch_outstanding(),
        "Missing Open with executable leaves no startup request or locks outstanding");
     if(wb_reply_port)DeleteMsgPort(wb_reply_port);
     wb_reply_port=NULL;
    }
    notify_stop();notify_refresh_ticks=0;
}

static void qa_mkdir(const char *path){BPTR lock=CreateDir((STRPTR)path);if(lock)UnLock(lock);}
static int qa_text(const char *path,const char *text)
{BPTR file=Open((STRPTR)path,MODE_NEWFILE);int ok;if(!file)return 0;ok=FPuts(file,(STRPTR)text)>=0;Close(file);return ok;}
static int qa_contains(const char *path,const char *text)
{BPTR file=Open((STRPTR)path,MODE_OLDFILE);char value[80];LONG n;if(!file)return 0;n=Read(file,value,sizeof(value)-1);Close(file);if(n<0)return 0;value[n]=0;return !strcmp(value,text);}
static void qa_package_cache(void)
{
    char first[BEAM_MAX_PATH],second[BEAM_MAX_PATH],helper[BEAM_MAX_PATH],extra[BEAM_MAX_PATH];
    struct FileInfoBlock *info;BPTR lock;struct DateStamp stamp;int have_stamp=0;
    qa_mkdir("T:Beam68CacheQA");qa_mkdir("T:Beam68CacheQA/A");qa_mkdir("T:Beam68CacheQA/B");
    qa_mkdir("T:Beam68CacheQA/A/Common");qa_mkdir("T:Beam68CacheQA/B/Common");
    qa_text("T:Beam68CacheQA/A/Common/Tool","Executable");qa_text("T:Beam68CacheQA/B/Common/Tool","Executable");
    qa_text("T:Beam68CacheQA/A/Common/helper","First");qa_text("T:Beam68CacheQA/B/Common/helper","Other");
    cfg.plugin_cache=1;memset(&plugin_requests,0,sizeof(plugin_requests));
    check_ui(plugin_cached_command("T:Beam68CacheQA/A/Common/Tool",first,sizeof(first)),"Cache first package including its helper");
    beam_requests_reserve(&plugin_requests,++plugin_serial,0);
    check_ui(plugin_cached_command("T:Beam68CacheQA/B/Common/Tool",second,sizeof(second)) && strcmp(first,second),"Same-named plugin drawers have separate caches while requests are outstanding");
    beam_parent_drawer(first,helper,sizeof(helper));AddPart(helper,"helper",sizeof(helper));
    beam_parent_drawer(second,extra,sizeof(extra));AddPart(extra,"helper",sizeof(extra));
    check_ui(qa_contains(helper,"First") && qa_contains(extra,"Other"),"Second plugin cannot replace the first child's supporting files");
    memset(&plugin_requests,0,sizeof(plugin_requests));
    lock=Lock("T:Beam68CacheQA/A/Common/helper",ACCESS_READ);info=AllocDosObject(DOS_FIB,NULL);
    if(lock && info && Examine(lock,info)){stamp=info->fib_Date;have_stamp=1;}
    if(lock)UnLock(lock);
    if(info)FreeDosObject(DOS_FIB,info);
    qa_text("T:Beam68CacheQA/A/Common/helper","Fresh");
    if(have_stamp)SetFileDate("T:Beam68CacheQA/A/Common/helper",&stamp);
    check_ui(plugin_cached_command("T:Beam68CacheQA/A/Common/Tool",first,sizeof(first)) && qa_contains(helper,"Fresh"),
        "Helper-only edits refresh even with unchanged executable, helper size and timestamp");
    DeleteFile("T:Beam68CacheQA/A/Common/helper");qa_mkdir("T:Beam68CacheQA/A/Common/sub");
    qa_text("T:Beam68CacheQA/A/Common/sub/data","Nested");
    check_ui(plugin_cached_command("T:Beam68CacheQA/A/Common/Tool",first,sizeof(first)),"Added nested files and removed helpers refresh the cached tree");
    lock=Lock(helper,ACCESS_READ);check_ui(!lock,"Deleted helper does not survive in cache");if(lock)UnLock(lock);
    beam_parent_drawer(first,extra,sizeof(extra));AddPart(extra,"sub/data",sizeof(extra));
    check_ui(qa_contains(extra,"Nested"),"Nested support data is copied completely");
    {char deep[BEAM_MAX_PATH];int depth;
     strcpy(deep,"T:Beam68CacheQA/A/Common");
     for(depth=0;depth<18;depth++){AddPart(deep,"d",sizeof(deep));qa_mkdir(deep);}
     check_ui(!plugin_cached_command("T:Beam68CacheQA/A/Common/Tool",first,sizeof(first)),
        "Deep package falls back without running an incomplete RAM copy");}
    cfg.plugin_cache=0;
}
static void qa_visual_reload(void)
{
    static struct BeamConfig next;struct MsgPort *watched;int frames,old_plugins=plugin_count;
    beam_config_defaults(&cfg);cfg.plugin_file_count=cfg.disabled_plugin_count=0;
    cfg.index_games=cfg.index_rexx=0;cfg.dir_count=1;strcpy(cfg.dirs[0],"T:Beam68CacheQA/A");
    check_ui(beam_config_write(&cfg,BEAM_CONFIG_SESSION),"Create isolated session configuration for reload test");
    beam_config_defaults(&next);check_ui(beam_config_read_active(&next),"Read normalized active configuration");cfg=next;
    notify_start();scan_begin(1);
    check_ui(scan_push(cfg.dirs[0],0,0),"Open an in-progress scan frame before reloading");
    scan_root=1;watched=notify_port;frames=scan_frames_used;
    next=cfg;next.theme=BEAM_THEME_LATTE;next.row_spacing=cfg.row_spacing==7?8:7;
    check_ui(config_runtime_equal(&cfg,&next) && !config_appearance_equal(&cfg,&next),"Appearance classification excludes runtime changes");
    check_ui(beam_config_write(&next,BEAM_CONFIG_SESSION) && reload_config(),"Apply appearance edit through actual configuration reload");
    check_ui(notify_port==watched && scan_frames_used==frames && scan_active && plugin_count==old_plugins && cfg.theme==BEAM_THEME_LATTE,
        "Appearance reload retains notification port, in-progress walk and plugin catalogue");
    next=cfg;next.plugin_timeout++;
    check_ui(!config_runtime_equal(&cfg,&next),"Runtime setting changes cannot use appearance shortcut");
    qa_finish_scan();notify_stop();
}
static void qa_offline_volume(void)
{
    BPTR lock;struct Process *process=(struct Process *)FindTask(NULL);APTR original=process->pr_WindowPtr;
    beam_index_clear(&beam_index);beam_config_defaults(&cfg);cfg.plugin_file_count=cfg.disabled_plugin_count=0;
    cfg.index_games=cfg.index_rexx=0;cfg.index_files=cfg.index_drawers=1;cfg.dir_count=1;
    strcpy(cfg.dirs[0],"Beam68OfflineQA:");lock=Lock("T:Beam68CacheQA/A",ACCESS_READ);
    check_ui(lock && AssignLock("Beam68OfflineQA",lock),"Create a disposable removable-volume stand-in");
    scan_begin(1);qa_finish_scan();
    check_ui(beam_index_find(&beam_index,"Beam68OfflineQA:Common/Tool")>=0,"Available volume is indexed");
    AssignLock("Beam68OfflineQA",0);scan_begin(1);qa_finish_scan();
    check_ui(scan_unreadable>0 && beam_index_find(&beam_index,"Beam68OfflineQA:Common/Tool")>=0,
        "Unavailable root reports failure and retains previous searchable entries");
    strcpy(query,"Tool");help_mode=rows_active=ext_active=browse_active=selection_lost=0;args_item=-1;
    action_mode=BEAM_ACTION_LAUNCH;results[0]=beam_index_find(&beam_index,"Beam68OfflineQA:Common/Tool");result_count=1;selected=0;
    launch_selected();check_ui(strstr(status,"Reconnect")!=NULL,"Actual launcher refuses an offline indexed result with recovery guidance");
    check_ui(!available_result("Beam68OfflineQA:Common/Tool") && strstr(status,"Reconnect") &&
        process->pr_WindowPtr==original,"Unavailable launch explains recovery without leaving requesters suppressed");
    lock=Lock("T:Beam68CacheQA/A",ACCESS_READ);check_ui(lock && AssignLock("Beam68OfflineQA",lock),"Reconnect disposable volume");
    scan_begin(1);qa_finish_scan();check_ui(!scan_unreadable && available_result("Beam68OfflineQA:Common/Tool"),"Explicit rescan recovers after reconnect");
    AssignLock("Beam68OfflineQA",0);notify_stop();
}

static void search_features_qa(void)
{
    char saved[BEAM_QUERY_LEN+1],name[BEAM_MAX_NAME],record[BEAM_MAX_PATH];
    struct QAWindowAction close_details[]={ {0,0,NULL,0} };
    choose_category(0);strcpy(query,"Editor");query_cursor=6;search_items();
    {
        int baseline[BEAM_MAX_RESULTS],n=result_count,j,steps=0;
        memcpy(baseline,results,sizeof(baseline));
        async_search_enabled=1;search_items();
        while(indexed_search_busy && steps++<100)indexed_search_step();
        check_ui(!indexed_search_busy && result_count==n && !memcmp(baseline,results,(size_t)n*sizeof(int)),"Sliced search preserves synchronous ranking");
        for(j=0;j<40;j++){char path[80];sprintf(path,"T:BatchFixture%02d",j);index_add(path,BEAM_ITEM_FILE,BEAM_ROOT_NONE);}
        strcpy(query,"BatchFixture");search_items();
        check_ui(indexed_search_busy && indexed_job.cursor<=32,"Search yields after bounded work");
        strcpy(query,"Editor");search_items();steps=0;
        while(indexed_search_busy && steps++<100)indexed_search_step();
        check_ui(!indexed_search_busy && result_count==n && !memcmp(baseline,results,(size_t)n*sizeof(int)),"New query replaces unfinished matching without stale rows");
        render();search_items();
        check_ui(indexed_search_busy && result_count==n && !selection_lost,"Same-query refresh retains complete rows without a false selection loss");
        steps=0;while(indexed_search_busy && steps++<100)indexed_search_step();render();
        strcpy(query,"BatchFixture");search_pending=1;render_parts(BEAM_RENDER_HEADER);
        check_ui(!strcmp(selection_query,"Editor"),"Typed header cannot label old result selection with the new query");
        search_items();check_ui(indexed_search_busy && !result_count && !selection_lost,"New query clears obsolete rows without a phantom missing selection");
        ++index_generation;indexed_search_step();
        check_ui(!indexed_search_busy && !cand_valid,"Index mutation invalidates unfinished candidate bitmap");
        for(j=item_count-1;j>=0;j--)if(strstr(items[j].path,"BatchFixture")){char path[BEAM_MAX_PATH];strcpy(path,items[j].path);beam_index_remove(&beam_index,path,NULL,0);}
        ++index_generation;async_search_enabled=0;strcpy(query,"Editor");search_items();
    }
    begin_saved_search();check_ui(save_search_mode && !result_count,"Save search enters a name editor without executing");
    strcpy(query,"Draft");query_cursor=5;search_items();
    send_ui(IDCMP_RAWKEY,RAW_ESCAPE,0,0);send_ui(IDCMP_VANILLAKEY,27,0,0);
    check_ui(!save_search_mode && !strcmp(query,"Editor") && window,"Escape cancels only saved-search naming");
    beam_saved_search_make("Editor tools","Editor",record,sizeof(record));
    begin_saved_search();strcpy(query,"Editor tools");query_cursor=12;commit_saved_search();
    if(save_search_mode || !beam_favorites_contains(&favorites,record))printf("SAVE DIAGNOSTIC mode=%d status=%s source=%s favorite_count=%u error=%ld\n",save_search_mode,status,save_search_query,(unsigned int)favorites.count,(long)IoErr());
    check_ui(!save_search_mode && beam_saved_search_make("Editor tools","Editor",record,sizeof(record)) && beam_favorites_contains(&favorites,record),"Named local search persists as a favorite");
    if(save_search_mode){cancel_saved_search();beam_favorites_remove(&favorites,record);return;}
    strcpy(query,"Editor tools");query_cursor=(int)strlen(query);search_items();
    {int index=beam_index_find(&beam_index,record),i;for(i=0;i<result_count;i++)if(results[i]==index)selected=i;
     action_mode=BEAM_ACTION_LAUNCH;launch_selected();
     check_ui(window && !strcmp(query,"Editor"),"Selecting a saved search loads its query and leaves launcher open");}
    check_ui(beam_saved_search_parse(record,name,sizeof(name),saved,sizeof(saved)) && !strcmp(saved,"Editor"),"Stored category/query payload round trips");
    if(qa_window_start("Beam68 - Result details",close_details,1)) {
        printf("DETAILS target kind=%d path=%s\n",items[results[selected]].kind,items[results[selected]].path);fflush(stdout);
        result_details(&items[results[selected]]);
        check_ui(qa_window_join() && window && !strcmp(query,"Editor"),"Result details opens/closes without losing query or launching");
    } else check_ui(0,"Result details test driver starts");
    if(window->WScreen->Height>225){
        struct BeamItem fixture;char fixture_path[]="T:Beam68PreviewQA.txt";FILE *file=fopen(fixture_path,"wb");
        memset(&fixture,0,sizeof(fixture));fixture.path=fixture_path;fixture.name="Preview fixture";fixture.kind=BEAM_ITEM_FILE;
        if(file){fputs("Read-only preview fixture.",file);fclose(file);}
        if(qa_window_start("Beam68 - Text preview",close_details,1)){
            result_inspect(&fixture,1);check_ui(qa_window_join() && window && !strcmp(query,"Editor"),"Text preview opens and closes without launching or replacing the query");
        }else check_ui(0,"Start text preview driver");
        DeleteFile((STRPTR)fixture.path);
    }
    check_ui(beam_favorites_remove(&favorites,record),"Remove only the named QA search after its transaction");beam_favorites_save(&favorites,BEAM_FAVS_ENVARC);
    beam_favorites_save(&favorites,BEAM_FAVS_SESSION);index_query_favorites();
}

/* A fresh install caches inside a directory that is itself being watched. */
static int settle_index(int *rescans,int *blanked,int *lost)
{
    int ticks,idle=0,had_rows=result_count>0;
    for(ticks=0;ticks<300 && idle<20;ticks++) {
        struct IntuiMessage *message;
        while((message=(struct IntuiMessage *)GetMsg(window->UserPort)))ReplyMsg((struct Message *)message);
        SetSignal(0,1UL<<window->UserPort->mp_SigBit);
        notify_drain();
        if(indexed_search_busy){indexed_search_step();if(!indexed_search_busy)render();}
        if(scan_active && !indexed_search_busy)scan_step();
        if(search_pending)render();
        if(!scan_active && notify_refresh_ticks){notify_refresh_ticks=0;if(notify_scan_next())++*rescans;}
        if(had_rows && indexed_search_busy && !result_count)++*blanked;
        if(selection_lost)++*lost;
        if(result_count)had_rows=1;
        idle=scan_active || indexed_search_busy || notify_refresh_ticks?0:idle+1;
        Delay(1);
    }
    return idle==20;
}
static void fresh_cache_refresh_qa(void)
{
    char root[100],drawer[120],path[BEAM_MAX_PATH+12],saved_cache[BEAM_MAX_PATH];BPTR lock=0;
    int i,rescans=0,blanked=0,lost=0;unsigned long before;
    for(i=0;i<100;i++){sprintf(root,"T:Beam68FreshCacheQA%02d",i);lock=CreateDir(root);if(lock)break;}
    check_ui(lock!=0,"Create fresh-install notification fixture");if(!lock)return;UnLock(lock);
    sprintf(drawer,"%s/Beam68",root);lock=CreateDir(drawer);if(lock)UnLock(lock);
    for(i=0;i<96;i++){sprintf(path,"%s/Find%03d.txt",root,i);qa_write_file(path);}
    notify_stop();scan_cancel();beam_index_free(&beam_index);
    check_ui(beam_index_init(&beam_index,256),"Allocate fresh index fixture");
    beam_config_defaults(&cfg);cfg.max_items=256;cfg.dir_count=1;strcpy(cfg.dirs[0],root);
    cfg.plugin_file_count=cfg.disabled_plugin_count=0;cfg.index_files=cfg.index_cache=1;
    cfg.index_drawers=cfg.scan_icons=cfg.scan_executables=cfg.index_rexx=0;strcpy(cfg.file_patterns,"*.txt");
    strcpy(saved_cache,index_cache_path);sprintf(index_cache_path,"%s/Beam68.index",drawer);
    result_count=0;selection_lost=selection_is_item=indexed_published_valid=0;plugin_discovery=-1;
    strcpy(query,"Find");query_cursor=4;async_search_enabled=1;
    notify_start();scan_begin(all_roots());search_items();
    check_ui(settle_index(&rescans,&blanked,&lost),"Fresh indexing with its cache inside a watched drawer reaches idle");
    check_ui(rescans<=4 && !blanked && !lost && result_count>0,"Cache notifications do not loop, blank published rows or lose selection");
    before=(unsigned long)rescans;sprintf(path,"%s/FindNew.txt",root);qa_write_file(path);
    check_ui(settle_index(&rescans,&blanked,&lost) && rescans>(int)before && beam_index_find(&beam_index,path)>=0,"Real filesystem changes still rescan and become searchable");
    check_ui(rescans<=8 && !blanked && !lost,"Refresh after an external edit settles with stable results");
    render();
    if(selected>=0 && selected<result_count) {
        int target=results[selected],steps=0;
        DeleteFile((STRPTR)items[target].path);items[target].flags|=BEAM_ITEM_FLAG_STALE;
        reconcile_scan(1);++index_generation;search_items();
        check_ui(indexed_search_busy && selected<0,"Removed selected row is withheld while its replacement ranking is pending");
        strcpy(status,"Selection guard sentinel");action_mode=BEAM_ACTION_COPY;launch_selected();
        check_ui(!strcmp(status,"Selection guard sentinel"),"Enter with a removed pending selection cannot act on another row");
        while(indexed_search_busy && steps++<200)indexed_search_step();
        check_ui(!indexed_search_busy && selection_lost,"A genuinely disappeared selection remains guarded after refresh");
    }
    notify_stop();scan_cancel();indexed_search_busy=0;async_search_enabled=0;indexed_published_valid=0;
    for(i=0;i<96;i++){sprintf(path,"%s/Find%03d.txt",root,i);DeleteFile(path);}
    sprintf(path,"%s/FindNew.txt",root);DeleteFile(path);
    DeleteFile(index_cache_path);sprintf(path,"%s.bak",index_cache_path);DeleteFile(path);
    sprintf(path,"%s.new",index_cache_path);DeleteFile(path);sprintf(path,"%s.old",index_cache_path);DeleteFile(path);
    DeleteFile(drawer);DeleteFile(root);strcpy(index_cache_path,saved_cache);result_count=0;selection_is_item=selection_lost=0;
}

static void manual_notifications_qa(void)
{
    struct MsgPort *port;struct ANMessage *m;int dirs=cfg.dir_count;
    Forbid();port=FindPort(AN_PORT);Permit();if(port){check_ui(0,"Isolated notification fixture port is free");return;}
    port=CreateMsgPort();if(!port){check_ui(0,"Create notification fixture port");return;}
    port->mp_Node.ln_Name=(char *)AN_PORT;Forbid();AddPort(port);Permit();
    cfg.dir_count=0;beam_notifications_enable(1);
    scan_begin(0);
    check_ui(!GetMsg(port),"Automatic scan completion emits no notification");
    scan_begin_manual(0);m=(struct ANMessage *)GetMsg(port);
    check_ui(m && !strcmp(m->request.event.source,"Indexing") && m->request.event.severity==AN_INFO,"Explicit scan completion emits one notification");
    if(m){Forbid();m->phase=AN_REPLIED;m->response.result=AN_OK;ReplyMsg(&m->message);Permit();beam_notifications_poll();}
    cfg.dir_count=1;strcpy(cfg.dirs[0],"T:MissingNotificationFixture");
    scan_begin_manual(1);qa_finish_scan();m=(struct ANMessage *)GetMsg(port);
    check_ui(m && m->request.event.severity==AN_ERROR,"Explicit unreadable scan reports incomplete");
    if(m){Forbid();m->phase=AN_REPLIED;m->response.result=AN_OK;ReplyMsg(&m->message);Permit();beam_notifications_poll();}
    scan_begin_manual(1);scan_cancel();
    check_ui(!GetMsg(port) && !manual_scan_serial,"Cancelled scan emits no failure notification");
    beam_notifications_close();Forbid();RemPort(port);Permit();DeleteMsgPort(port);cfg.dir_count=dirs;
}

static void icon_only_projects_qa(void)
{
    const char *path="T:Beam68IconOnlyQA",*orphan="T:Beam68OrphanToolQA";
    struct DiskObject *icon=GetDiskObject((STRPTR)"Builds:Beam68/Install");
    struct Process *process=(struct Process *)FindTask(NULL);APTR saved_window_ptr=process->pr_WindowPtr;
    char *original_tool;UBYTE original_type;BPTR lock;int index,ticks,ok=0;FILE *file;char text[340];
    check_ui(icon!=NULL,"Read project icon fixture");if(!icon)return;
    original_tool=icon->do_DefaultTool;original_type=icon->do_Type;
    icon->do_Type=WBPROJECT;icon->do_DefaultTool=(STRPTR)"Builds:OpenWithReceiver";
    check_ui(PutDiskObject((STRPTR)path,icon),"Create icon-only Workbench project");
    icon->do_Type=WBTOOL;check_ui(PutDiskObject((STRPTR)orphan,icon),"Create orphan tool icon negative fixture");
    icon->do_DefaultTool=original_tool;icon->do_Type=original_type;FreeDiskObject(icon);
    lock=quiet_lock(path);check_ui(!lock,"Project intentionally has no separate data file");if(lock)UnLock(lock);
    check_ui(available_launch_target(path,BEAM_ITEM_WORKBENCH) && available_launch_target(path,BEAM_ITEM_FILE),
        "Icon-only projects pass indexed and file/plugin Workbench availability checks");
    check_ui(!available_result(path) && !available_launch_target(path,BEAM_ITEM_SHELL),
        "Raw executable checks do not substitute a project icon");
    check_ui(!available_launch_target(orphan,BEAM_ITEM_WORKBENCH),"Missing tool executable remains unavailable despite its orphan icon");
    check_ui(!available_launch_target("Beam68MissingIconVolumeQA:Missing",BEAM_ITEM_WORKBENCH) &&
        process->pr_WindowPtr==saved_window_ptr,"Missing-volume icon probe suppresses requesters and restores process state");
    beam_index_clear(&beam_index);index=index_add(path,BEAM_ITEM_WORKBENCH,BEAM_ROOT_NONE);
    result_count=1;results[0]=index;selected=0;args_item=-1;help_mode=ext_active=rows_active=browse_active=selection_lost=0;
    action_mode=BEAM_ACTION_LAUNCH;plugin_discovery=-1;cfg.history=0;strcpy(query,"Icon only fixture");
    DeleteFile((STRPTR)"T:Beam68OpenWithQA.txt");launch_selected();
    for(ticks=0;ticks<250 && !ok;ticks++){
        file=fopen("T:Beam68OpenWithQA.txt","r");if(file){text[0]=0;fgets(text,sizeof(text),file);ok=!strncmp(text,"PASS",4);fclose(file);}if(!ok)Delay(1);
    }
    check_ui(ok,"Actual launcher opens an icon-only project's default tool with WBStartup arguments");
    DeleteFile((STRPTR)"T:Beam68IconOnlyQA.info");DeleteFile((STRPTR)"T:Beam68OrphanToolQA.info");DeleteFile((STRPTR)"T:Beam68OpenWithQA.txt");
    check_ui(!available_launch_target(path,BEAM_ITEM_WORKBENCH),"Removing the project icon makes a cached icon-only entry unavailable");
    lock=quiet_lock("SYS:System/Shell");
    if(!lock){
        check_ui(available_launch_target("SYS:System/Shell",BEAM_ITEM_WORKBENCH),"Real system Shell.info is accepted without a Shell file");
        check_ui(workbench_open("SYS:System/Shell",BEAM_ITEM_WORKBENCH),"Workbench accepts the real Shell icon-only project launch");
    }else{UnLock(lock);check_ui(available_launch_target("SYS:System/Shell",BEAM_ITEM_WORKBENCH),"System Shell file is available");}
}

static struct Library *BookmarkOpenURLBase;
#define OpenURLBase BookmarkOpenURLBase
#include <proto/openurl.h>
#undef OpenURLBase
static void bookmark_browser_qa(void)
{
    struct URL_Prefs prefs,*original;struct URL_BrowserNode profile;
    struct TagItem no_save[]={{URL_SetPrefs_Save,FALSE},{TAG_DONE,0}};
    struct MsgPort *port;struct RexxMsg *message=NULL;int ticks;
    BookmarkOpenURLBase=OpenLibrary("Builds:openurl.library",7);
    RexxSysBase=(struct RxsLib *)OpenLibrary("rexxsyslib.library",0);
    check_ui(BookmarkOpenURLBase && RexxSysBase,"Open official runtime for production bookmark launch");
    if(!BookmarkOpenURLBase || !RexxSysBase)return;
#define OpenURLBase BookmarkOpenURLBase
    original=URL_GetPrefsA(NULL);if(!original){check_ui(0,"Snapshot private browser profile");return;}
    memset(&prefs,0,sizeof(prefs));memset(&profile,0,sizeof(profile));
    prefs.up_Version=PREFS_VERSION;prefs.up_DefLaunch=TRUE;
    NewList((struct List *)&prefs.up_BrowserList);NewList((struct List *)&prefs.up_MailerList);NewList((struct List *)&prefs.up_FTPList);
    strcpy(profile.ubn_Name,"Bookmark fixture");strcpy(profile.ubn_Port,"BEAM_BOOKMARK_BROWSER");
    strcpy(profile.ubn_Path,"C:Echo >AutoRun:unexpected-browser-launch.txt %u");strcpy(profile.ubn_OpenURLWCmd,"NEWTAB %u");
    AddTail((struct List *)&prefs.up_BrowserList,(struct Node *)&profile);
    check_ui(URL_SetPrefsA(&prefs,no_save),"Configure disposable bookmark browser profile");
    port=CreateMsgPort();if(!port){check_ui(0,"Create bookmark receiver");goto restore;}
    port->mp_Node.ln_Name=(STRPTR)"BEAM_BOOKMARK_BROWSER.1";Forbid();AddPort(port);Permit();
    beam_index_free(&beam_index);beam_index_init(&beam_index,64);
    index_add("https://example.test/first",BEAM_ITEM_BOOKMARK,BEAM_ROOT_NONE);
    result_count=1;results[0]=0;selected=0;args_item=-1;rows_active=browse_active=help_mode=selection_lost=0;
    action_mode=BEAM_ACTION_LAUNCH;plugin_discovery=-1;cfg.history=0;
    strcpy(cfg.url_command,"Builds:OpenURL \"{url}\"");strcpy(query,"bookmark fixture");
    launch_selected();
    check_ui(browser_job && browser_job->worker,"Bookmark launches without treating its URL as a filesystem path");
    launch_selected();check_ui(browser_job && strstr(status,"awaiting"),"Pending bookmark handoff blocks duplicate launch");
    for(ticks=0;ticks<500 && !message;ticks++){message=(struct RexxMsg *)GetMsg(port);if(!message)Delay(1);}
    check_ui(message && IsRexxMsg(message) && !strcmp((char *)message->rm_Args[0],"NEWTAB https://example.test/first"),
        "Production bookmark dispatch uses the shared acknowledged new-tab route");
    if(message){message->rm_Result1=10;message->rm_Result2=0;ReplyMsg((struct Message *)message);message=NULL;}
    for(ticks=0;ticks<500 && browser_job;ticks++){browser_poll();if(browser_job)Delay(1);}
    printf("BOOKMARK rejection job=%p done=%d result=%ld notice=%s status=%s\n",(void *)browser_job,browser_job?browser_job->done:-1,browser_job?browser_job->result:-1,browser_job?browser_job->notice:"none",status);
    check_ui(!browser_job && strstr(status,"rejected"),"Bookmark rejection is reported and releases the active job");
    launch_selected();
    for(ticks=0;ticks<500 && !message;ticks++){message=(struct RexxMsg *)GetMsg(port);if(!message)Delay(1);}
    if(message){message->rm_Result1=0;message->rm_Result2=0;ReplyMsg((struct Message *)message);message=NULL;}
    for(ticks=0;ticks<500 && browser_job;ticks++){browser_poll();if(browser_job)Delay(1);}
    printf("BOOKMARK success job=%p status=%s\n",(void *)browser_job,status);
    check_ui(!browser_job && strstr(status,"Link sent"),"Bookmark can be retried successfully after a failed handoff");
    {BPTR lock=Lock((STRPTR)"AutoRun:unexpected-browser-launch.txt",ACCESS_READ);check_ui(!lock,"Bookmark never starts another browser when a running profile accepts delivery");if(lock)UnLock(lock);}
    if(browser_job){beam_command_close(browser_job);FreeVec(browser_job);browser_job=NULL;}beam_browser_cleanup();
    Forbid();RemPort(port);Permit();DeleteMsgPort(port);
restore:
    URL_SetPrefsA(original,no_save);URL_FreePrefsA(original,NULL);
#undef OpenURLBase
    CloseLibrary(BookmarkOpenURLBase);BookmarkOpenURLBase=NULL;
    CloseLibrary((struct Library *)RexxSysBase);RexxSysBase=NULL;
}

static int ui_qa_main(int argc,char **argv)
{
    (void)argc;(void)argv;
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    CxBase=OpenLibrary("commodities.library",39);IconBase=OpenLibrary("icon.library",39);
    WorkbenchBase=OpenLibrary("workbench.library",0);
    if(!IntuitionBase || !GfxBase || !CxBase || !IconBase || !init_timer())return 20;
    beam_config_defaults(&cfg);cfg.plugin_file_count=cfg.disabled_plugin_count=0;
    plugins_loaded=1;args_item=-1;plugin_discovery=-1;
    if(!beam_index_init(&beam_index,64))return 20;
    index_add("SYS:Tools/Editor",BEAM_ITEM_WORKBENCH,BEAM_ROOT_NONE);
    index_add("Work:Documents/Editor.txt",BEAM_ITEM_FILE,BEAM_ROOT_NONE);
    if(argc>1 && !strcmp(argv[1],"browser")){bookmark_browser_qa();goto cleanup;}
    screen_ui(200,1);screen_ui(400,0);
    qa_incremental_index();
    qa_package_cache();qa_visual_reload();qa_offline_volume();
    manual_notifications_qa();
    icon_only_projects_qa();
cleanup:
    check_ui(1,"Begin native QA cleanup");
    beam_index_free(&beam_index);check_ui(1,"Index released");cleanup_timer();check_ui(1,"Timer released");
    if(WorkbenchBase)CloseLibrary(WorkbenchBase);
    check_ui(1,"Workbench library released");
    CloseLibrary(IconBase);check_ui(1,"Icon library released");
    CloseLibrary(CxBase);check_ui(1,"Commodities library released");
    CloseLibrary((struct Library *)GfxBase);check_ui(1,"Graphics library released");
    CloseLibrary((struct Library *)IntuitionBase);check_ui(1,"Intuition library released");
    puts(failures?"Launcher UI QA: FAIL":"Launcher UI QA: PASS");return failures?20:0;
}

int main(int argc,char **argv)
{return beam_run_with_stack(BEAM_STACK_MINIMUM,ui_qa_main,argc,argv);}
