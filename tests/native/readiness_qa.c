#define main beam68_preferences_production_main
#include "../../src/prefs.c"
#undef main
#include "qa_window_driver.h"
static int readiness_failed;
static void check_ready(int ok,const char *name)
{printf("%s: %s\n",ok?"PASS":"FAIL",name);if(!ok)readiness_failed++;}
static int check_server(const char *argument)
{
    char command[160];int ticks;
    sprintf(command,"Run >NIL: Builds:ReadinessService %s",argument);
    if(SystemTags((STRPTR)command,NP_StackSize,16384UL,TAG_DONE)!=0)return 0;
    for(ticks=0;ticks<100 && !dependency_port(AMIHASS_PORT);ticks++)Delay(1);
    return dependency_port(AMIHASS_PORT);
}
static void prefs_feature_qa(void)
{
    struct QAWindowAction find_font[]={{1,13,"font size",0}};
    struct QAWindowAction find_plugin[]={{1,13,"Aminet",0}};
    struct QAWindowAction no_match[]={{1,13,"zzzz no setting",0},{4,0,NULL,0}};
    struct QAWindowAction apply_rules[]={{1,1,NULL,0},{2,0,"2",2},{3,0,"*.txt",0},{5,0,NULL,0}};
    struct QAWindowAction cancel_rules[]={{2,0,"0",0},{3,0,"*.mod",0},{6,0,NULL,0}};
    struct QAWindowAction invalid_rules[]={{1,1,NULL,0},{2,0,"17",17},{3,0,"bad|pattern",0},{5,0,NULL,0},{6,0,NULL,0}};
    struct QAWindowAction edit_search[]={{1,0,"Tools renamed",0},{2,0,"file:guide",0},{3,0,NULL,0}};
    struct QAWindowAction cancel_search[]={{1,0,"Cancelled",0},{2,0,"app:Nothing",0},{4,0,NULL,0}};
    struct QAWindowAction duplicate_search[]={{1,0,"Second",0},{3,0,NULL,0},{4,0,NULL,0}};
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    GadToolsBase=OpenLibrary("gadtools.library",39);
    if(!IntuitionBase || !GfxBase || !GadToolsBase){check_ready(0,"Open Preferences test libraries");goto finish;}
    prefs_locale_open();beam_config_defaults(&config);strcpy(config.install_dir,"Builds:Beam68");
    screen=LockPubScreen(NULL);if(!screen){check_ready(0,"Lock Preferences test screen");goto finish;}
    visual=GetVisualInfoA(screen,NULL);if(!visual){check_ready(0,"Get Preferences visual info");goto finish;}
    page=PAGE_GENERAL;if(!build_window()){check_ready(0,"Build Preferences test window");goto finish;}
    GT_SetGadgetAttrs(g[G_MAXITEMS],win,NULL,GTIN_Number,768UL,TAG_DONE);
    if(qa_window_start(pstr(PMSG_FIND_SETTINGS),find_font,1)) {
        search_settings();check_ready(qa_window_join() && pending_setting>=0,"Typing filters Settings search and Enter selects a match");
        open_pending_setting();check_ready(page==PAGE_ACCESSIBILITY && g[G_FONT_SIZE] && config.max_items==768,"Jump to font size preserves pending edits");
    }else check_ready(0,"Start Preferences search driver");
    if(qa_window_start(pstr(PMSG_FIND_SETTINGS),find_plugin,1)) {
        search_settings();check_ready(qa_window_join() && pending_setting_plugin>=0,"Search finds an installed disabled plugin");
        open_pending_setting();check_ready(page==PAGE_PLUGINS && selection>=0 && strstr(plugin_metadata[selection].name,"Aminet") && !beam_plugin_enabled(&config,config.plugin_files[selection]),"Plugin jump highlights it without enabling or executing it");
    }else check_ready(0,"Start plugin search driver");
    if(qa_window_start(pstr(PMSG_FIND_SETTINGS),no_match,2)) {
        search_settings();check_ready(qa_window_join() && pending_setting<0,"No-match search cannot jump and Cancel leaves preferences open");
    }else check_ready(0,"Start no-match search driver");
    {
        int i,found=-1;struct MsgPort *reply;struct IntuiMessage click;
        struct Gadget *section;
        switch_page(PAGE_GENERAL);section=g[G_SECTION_LAST];reply=CreateMsgPort();
        check_ready(section && reply,"Notifications has a dedicated sidebar button");
        if(section && reply) {
            memset(&click,0,sizeof(click));click.ExecMessage.mn_ReplyPort=reply;
            click.ExecMessage.mn_Length=sizeof(click);click.Class=IDCMP_GADGETUP;
            click.IAddress=section;click.IDCMPWindow=win;PutMsg(win->UserPort,(struct Message *)&click);
            handle_events();check_ready(GetMsg(reply)!=NULL && pending_page==PAGE_NOTIFICATIONS,"Notifications sidebar event selects the new section");
            pending_page=-1;switch_page(PAGE_NOTIFICATIONS);
            check_ready(g[G_AMINOTIS] && !g[G_GROUP] && !config.aminotis,"Notification control is separate and remains off by default");
            GT_SetGadgetAttrs(g[G_AMINOTIS],win,NULL,GTCB_Checked,TRUE,TAG_DONE);
            switch_page(PAGE_EXTRAS);
            check_ready(config.aminotis && !g[G_AMINOTIS] && config.max_items==768,"Leaving Notifications preserves its pending choice and unrelated edits");
            for(i=0;i<SETTINGS_TARGET_COUNT;i++)if(settings_targets[i].gadget==G_AMINOTIS)found=i;
            pending_setting=found;pending_setting_plugin=-1;open_pending_setting();
            check_ready(found>=0 && page==PAGE_NOTIFICATIONS && g[G_AMINOTIS] && (g[G_AMINOTIS]->Flags&GFLG_SELECTED),"Find settings jumps to Notifications and restores the pending choice");
            GT_SetGadgetAttrs(g[G_AMINOTIS],win,NULL,GTCB_Checked,FALSE,TAG_DONE);collect_page();
        }
        if(reply)DeleteMsgPort(reply);
    }
    switch_page(PAGE_DIRS);selection=0;
    if(qa_window_start(pstr(PMSG_DIR_RULES),apply_rules,4)) {
        directory_rules();check_ready(qa_window_join() && config.dir_depth[0]==2 && !strcmp(config.dir_patterns[0],"*.txt") && config.dir_depth[1]==BEAM_DEPTH_INHERIT,"Drawer rule Apply changes only the selected pending root");
    }else check_ready(0,"Start drawer rule Apply driver");
    if(qa_window_start(pstr(PMSG_DIR_RULES),cancel_rules,3)) {
        directory_rules();check_ready(qa_window_join() && config.dir_depth[0]==2 && !strcmp(config.dir_patterns[0],"*.txt"),"Drawer rule Cancel discards field edits");
    }else check_ready(0,"Start drawer rule Cancel driver");
    if(qa_window_start(pstr(PMSG_DIR_RULES),invalid_rules,5)) {
        directory_rules();check_ready(qa_window_join() && config.dir_depth[0]==2 && !strcmp(config.dir_patterns[0],"*.txt"),"Invalid drawer rules remain uncommitted and cancellable");
    }else check_ready(0,"Start invalid drawer rule driver");
    switch_page(PAGE_FAVORITES);memset(&favorites,0,sizeof(favorites));favorites.count=2;
    beam_saved_search_make("Tools","app:Editor",favorites.paths[0],sizeof(favorites.paths[0]));
    beam_saved_search_make("Second","drawer:Tools",favorites.paths[1],sizeof(favorites.paths[1]));
    strcpy(favorites.groups[0],"Work");selection=0;show_selected_favorite();
    if(qa_window_start(pstr(PMSG_EDIT_SEARCH),edit_search,3)){
        char name[BEAM_MAX_NAME],query[BEAM_QUERY_LEN+1];edit_saved_search();
        check_ready(qa_window_join() && beam_saved_search_parse(favorites.paths[0],name,sizeof(name),query,sizeof(query)) &&
            !strcmp(name,"Tools renamed") && !strcmp(query,"file:guide") && !strcmp(favorites.groups[0],"Work"),"Saved-search Apply preserves group and stages name/query edits");
    }else check_ready(0,"Start saved-search edit driver");
    if(qa_window_start(pstr(PMSG_EDIT_SEARCH),cancel_search,3)){
        char before[BEAM_MAX_PATH];strcpy(before,favorites.paths[0]);edit_saved_search();
        check_ready(qa_window_join() && !strcmp(before,favorites.paths[0]),"Saved-search Cancel leaves prior pending entry unchanged");
    }else check_ready(0,"Start saved-search cancel driver");
    if(qa_window_start(pstr(PMSG_EDIT_SEARCH),duplicate_search,3)){
        char before[BEAM_MAX_PATH];strcpy(before,favorites.paths[0]);edit_saved_search();
        check_ready(qa_window_join() && !strcmp(before,favorites.paths[0]),"Duplicate saved-search name rejected without changing the entry");
    }else check_ready(0,"Start duplicate saved-search driver");
finish:
    close_window();if(visual){FreeVisualInfo(visual);visual=NULL;}
    if(screen){UnlockPubScreen(NULL,screen);screen=NULL;}
    prefs_locale_close();
    if(GadToolsBase){CloseLibrary(GadToolsBase);GadToolsBase=NULL;}
    if(GfxBase){CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;}
    if(IntuitionBase){CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;}
}

static int readiness_main(int argc,char **argv)
{
    static struct BeamPlugin p;struct MsgPort *port;char status[240];int ticks;
    if(argc>1 && !strcmp(argv[1],"PREFSQA")){prefs_feature_qa();return readiness_failed?20:0;}
    if(dependency_port(AMIHASS_PORT))return 20;
    strcpy(p.id,"org.beam68.amihass");plugin_readiness(&p,status,sizeof(status));
    check_ready(strstr(status,"Service unavailable")!=NULL,"Absent AmiHASS service reported locally");
    plugin_test_status(&p,status,sizeof(status));check_ready(strstr(status,"Service unavailable")!=NULL,"Missing service test exits without starting it");
    check_ready(check_server("ready"),"Fake read-only STATUS service started");
    plugin_test_status(&p,status,sizeof(status));check_ready(strstr(status,"connected server")!=NULL,"Connection test interprets connected STATUS");
    for(ticks=0;ticks<50 && dependency_port(AMIHASS_PORT);ticks++)Delay(1);
    check_ready(check_server("unconfigured"),"Fake unconfigured STATUS service started");
    plugin_test_status(&p,status,sizeof(status));check_ready(strstr(status,"Not configured")!=NULL,"Connection test distinguishes missing configuration");
    memset(&p,0,sizeof(p));strcpy(p.id,"org.beam68.dopus");p.setting_count=1;
    strcpy(p.setting_defs[0].key,"PORT");strcpy(p.setting_defs[0].default_value,"Beam68ReadinessQA");
    plugin_readiness(&p,status,sizeof(status));check_ready(strstr(status,"Service unavailable")!=NULL,"DOpus missing configured port reported");
    port=CreateMsgPort();if(!port)return 20;port->mp_Node.ln_Name="Beam68ReadinessQA";AddPort(port);
    plugin_readiness(&p,status,sizeof(status));check_ready(strstr(status,"Ready:")!=NULL,"DOpus configured port detected without commands");RemPort(port);DeleteMsgPort(port);
    p.setting_defs[0].default_value[0]=0;plugin_readiness(&p,status,sizeof(status));
    check_ready(strstr(status,"Not configured")!=NULL,"Blank DOpus port distinguished from unavailable service");
    memset(&p,0,sizeof(p));strcpy(p.id,"org.beam68.whdload");p.setting_count=1;
    strcpy(p.setting_defs[0].key,"COMMAND");strcpy(p.setting_defs[0].default_value,"RAM:DefinitelyNoWHDLoad");
    plugin_readiness(&p,status,sizeof(status));check_ready(strstr(status,"Missing WHDLoad")!=NULL,"Missing WHDLoad executable reported");
    memset(&p,0,sizeof(p));strcpy(p.id,"org.beam68.wikipedia");p.setting_count=1;
    strcpy(p.setting_defs[0].key,"CURL");strcpy(p.setting_defs[0].default_value,"RAM:DefinitelyNoCurl");
    plugin_readiness(&p,status,sizeof(status));check_ready(strstr(status,"Missing curl") || strstr(status,"Missing TCP/IP"),"Wikipedia dependencies checked without contacting server");
    prefs_feature_qa();
    puts(readiness_failed?"Plugin readiness QA: FAIL":"Plugin readiness QA: PASS");return readiness_failed?20:0;
}
int main(int argc,char **argv){return beam_run_with_stack(32768UL,readiness_main,argc,argv);}
