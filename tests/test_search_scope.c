#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "search_scope.h"
#include "favorites.h"
int main(void)
{
    char category[64];
    assert(beam_category_query(2,"app:paint",category,sizeof(category)));
    assert(!strcmp(category,"file:paint"));
    assert(beam_category_query(0,category,category,sizeof(category)));
    assert(!strcmp(category,"paint"));
    assert(beam_category_query(4,"drawer:tools",category,sizeof(category)));
    assert(!strcmp(category,"plugin:tools"));
    assert(!beam_category_query(7,"paint",category,sizeof(category)));
    assert(!beam_category_query(3,"paint",category,4));

    const char *text;
    assert(beam_search_scope_parse("health:clock",&text)==BEAM_SCOPE_HEALTH && !strcmp(text,"clock"));
    assert(beam_search_scope_parse("scan:failures",&text)==BEAM_SCOPE_SCAN_FAILURES);
    assert(beam_search_scope_parse("help",&text)==BEAM_SCOPE_PLUGIN && !*text);
    assert(beam_search_scope_parse("help:wiki",&text)==BEAM_SCOPE_PLUGIN && !strcmp(text,"wiki"));
    assert(beam_search_scope_parse("?",&text)==BEAM_SCOPE_ALL);
    assert(beam_search_scope_parse("helpful",&text)==BEAM_SCOPE_ALL);
    static char excluded[BEAM_MAX_EXCLUDED_DIRS][BEAM_MAX_PATH];
    assert(beam_search_scope_parse("app: screen",&text)==BEAM_SCOPE_APP);
    assert(!strcmp(text,"screen"));
    assert(beam_search_scope_parse("PLUGIN:music",&text)==BEAM_SCOPE_PLUGIN);
    assert(!strcmp(text,"music"));
    assert(beam_search_scope_parse("ordinary:query",&text)==BEAM_SCOPE_ALL);
    assert(!strcmp(text,"ordinary:query"));
    assert(beam_search_scope_kind_allowed(BEAM_SCOPE_APP,BEAM_ITEM_WORKBENCH));
    assert(!beam_search_scope_kind_allowed(BEAM_SCOPE_APP,BEAM_ITEM_FILE));
    assert(beam_search_scope_kind_allowed(BEAM_SCOPE_DRAWER,BEAM_ITEM_DRAWER));
    assert(beam_filename_patterns_match("readme.txt","*.txt,README.???"));
    assert(beam_filename_patterns_match("picture.iff","*.info;*.iff"));
    assert(!beam_filename_patterns_match("program","*.txt;*.iff"));
    assert(beam_filename_patterns_match("anything",""));
    strcpy(excluded[0],"SYS:Trashcan");
    strcpy(excluded[1],"Work:Cache");
    assert(beam_path_is_excluded("SYS:Trashcan/old",excluded,2));
    assert(!beam_path_is_excluded("SYS:Trashcan2/file",excluded,2));
    assert(beam_path_is_excluded("work:cache",excluded,2));
    strcpy(excluded[0],"Work:");assert(beam_path_is_excluded("work:Any/Path",excluded,1));
    strcpy(excluded[0],"SYS:Trashcan/");assert(beam_path_is_excluded("SYS:Trashcan",excluded,1));
    assert(!beam_path_is_excluded("SYS:Trashcan2",excluded,1));
    assert(beam_search_scope_parse("GAME: turrican",&text)==BEAM_SCOPE_GAME && !strcmp(text,"turrican"));
    assert(beam_search_scope_kind_allowed(BEAM_SCOPE_GAME,BEAM_ITEM_GAME));
    assert(!beam_search_scope_kind_allowed(BEAM_SCOPE_APP,BEAM_ITEM_GAME));
    assert(beam_search_scope_kind_allowed(BEAM_SCOPE_ALL,BEAM_ITEM_GAME));
    assert(beam_search_scope_parse("doc:report",&text)==BEAM_SCOPE_DOC && !strcmp(text,"report"));
    assert(beam_search_scope_parse("hidden:",&text)==BEAM_SCOPE_HIDDEN && !*text);
    assert(beam_search_scope_parse("mod:debris",&text)==BEAM_SCOPE_MODULE && !strcmp(text,"debris"));
    assert(beam_search_scope_parse("web:aminet",&text)==BEAM_SCOPE_WEB);
    assert(beam_search_scope_parse("snip:sig",&text)==BEAM_SCOPE_SNIPPET);
    assert(beam_search_scope_parse("stats:",&text)==BEAM_SCOPE_STATS);
    assert(beam_search_scope_kind_allowed(BEAM_SCOPE_WEB,BEAM_ITEM_BOOKMARK) &&
           !beam_search_scope_kind_allowed(BEAM_SCOPE_WEB,BEAM_ITEM_FILE));
    {char path[BEAM_MAX_PATH],name[BEAM_MAX_NAME],query[BEAM_QUERY_LEN+1];
     assert(beam_saved_search_make("Music ~ 100%", "file:*.mod",path,sizeof(path)));
     assert(!strchr(path,'*') && !strchr(path,'|'));
     assert(beam_saved_search_parse(path,name,sizeof(name),query,sizeof(query)));
     assert(!strcmp(name,"Music ~ 100%") && !strcmp(query,"file:*.mod"));
     assert(!beam_saved_search_make("Unsafe", "shell:Delete ALL",path,sizeof(path)));
     assert(!beam_saved_search_make("Unsafe", "ha:toggle light",path,sizeof(path)));
     assert(!beam_saved_search_make("Unsafe", "restart amiga",path,sizeof(path)));
     assert(!beam_saved_search_make("Unsafe", "game:random",path,sizeof(path)));
     assert(!beam_saved_search_make("Long", "app:Editor",path,10));
     assert(!beam_saved_search_parse("SEARCH:name~file:%00",name,sizeof(name),query,sizeof(query)));
     assert(!beam_saved_search_parse("SEARCH:name~file:%XZ",name,sizeof(name),query,sizeof(query)));
     assert(!beam_saved_search_parse("SEARCH:name~file:a~b",name,sizeof(name),query,sizeof(query)));
     assert(beam_saved_search_valid("prefs:") && beam_saved_search_valid(" fav:Games editor "));
    }
    {struct BeamFavorites f;char before[BEAM_MAX_PATH];
     memset(&f,0,sizeof(f));f.count=2;
     assert(beam_saved_search_make("One","app:Editor",f.paths[0],sizeof(f.paths[0])));
     assert(beam_saved_search_make("Two","file:guide",f.paths[1],sizeof(f.paths[1])));
     strcpy(f.groups[0],"Work");strcpy(before,f.paths[0]);
     assert(!beam_saved_search_edit(&f,0,"two","file:txt") && !strcmp(f.paths[0],before));
     assert(!beam_saved_search_edit(&f,0,"One","shell:Delete ALL") && !strcmp(f.paths[0],before));
     assert(beam_saved_search_edit(&f,0,"Renamed","drawer:Tools") && !strcmp(f.groups[0],"Work") && f.count==2);
    }
    puts("Search scopes, filename patterns and excluded drawers: PASS");
    return 0;
}
