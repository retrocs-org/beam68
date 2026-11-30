#include <string.h>
#include "search_scope.h"

static int lower_char(int c)
{ return (c>='A' && c<='Z')?c+32:c; }

static int prefix(const char *text,const char *word)
{
    while (*word) if (lower_char((unsigned char)*text++)!=
                       lower_char((unsigned char)*word++)) return 0;
    return 1;
}

int beam_search_scope_parse(const char *query,const char **text)
{
    static const struct { const char *name; int scope; } scopes[]={
        {"help:",BEAM_SCOPE_PLUGIN},{"help ",BEAM_SCOPE_PLUGIN},
        {"health:",BEAM_SCOPE_HEALTH},{"scan:failures",BEAM_SCOPE_SCAN_FAILURES},
        {"app:",BEAM_SCOPE_APP},{"file:",BEAM_SCOPE_FILE},
        {"drawer:",BEAM_SCOPE_DRAWER},{"plugin:",BEAM_SCOPE_PLUGIN},
        {"recent:",BEAM_SCOPE_RECENT},{"volume:",BEAM_SCOPE_VOLUME},
        {"fav:",BEAM_SCOPE_FAVORITE},{"game:",BEAM_SCOPE_GAME},
        {"doc:",BEAM_SCOPE_DOC},{"hidden:",BEAM_SCOPE_HIDDEN},
        {"mod:",BEAM_SCOPE_MODULE},{"script:",BEAM_SCOPE_SCRIPT},{"web:",BEAM_SCOPE_WEB},
        {"snip:",BEAM_SCOPE_SNIPPET},{"prefs:",BEAM_SCOPE_PREFS},{"stats:",BEAM_SCOPE_STATS},{NULL,BEAM_SCOPE_ALL}
    };
    int i;
    if (!query) query="";
    if (strlen(query)==4 && prefix(query,"help")) {
        if(text)*text=query+4;
        return BEAM_SCOPE_PLUGIN;
    }
    for (i=0;scopes[i].name;i++) {
        unsigned int n=(unsigned int)strlen(scopes[i].name);
        if (strlen(query)>=n && prefix(query,scopes[i].name)) {
            query+=n;while (*query==' ' || *query=='\t') ++query;
            if (text) *text=query;
            return scopes[i].scope;
        }
    }
    if (text) *text=query;
    return BEAM_SCOPE_ALL;
}

int beam_search_scope_kind_allowed(int scope,int kind)
{
    if (scope==BEAM_SCOPE_APP)
        return kind==BEAM_ITEM_WORKBENCH || kind==BEAM_ITEM_SHELL;
    if (scope==BEAM_SCOPE_FILE) return kind==BEAM_ITEM_FILE;
    if (scope==BEAM_SCOPE_DRAWER) return kind==BEAM_ITEM_DRAWER;
    if (scope==BEAM_SCOPE_VOLUME) return kind==BEAM_ITEM_VOLUME;
    if (scope==BEAM_SCOPE_GAME) return kind==BEAM_ITEM_GAME;
    if (scope==BEAM_SCOPE_MODULE) return kind==BEAM_ITEM_MODULE;
    if (scope==BEAM_SCOPE_SCRIPT) return kind==BEAM_ITEM_SCRIPT;
    if (scope==BEAM_SCOPE_WEB) return kind==BEAM_ITEM_BOOKMARK;
    if (scope==BEAM_SCOPE_SNIPPET) return kind==BEAM_ITEM_SNIPPET;
    if (scope==BEAM_SCOPE_PREFS) return kind==BEAM_ITEM_WORKBENCH || kind==BEAM_ITEM_SHELL;
    if (scope==BEAM_SCOPE_PLUGIN) return 0;
    return 1;
}

static int glob_match(const char *pattern,const char *text)
{
    while (*pattern) {
        if (*pattern=='*') {
            while (*pattern=='*') ++pattern;
            if (!*pattern) return 1;
            while (*text) {
                if (glob_match(pattern,text)) return 1;
                ++text;
            }
            return 0;
        }
        if (!*text) return 0;
        if (*pattern!='?' && lower_char((unsigned char)*pattern)!=
            lower_char((unsigned char)*text)) return 0;
        ++pattern;++text;
    }
    return !*text;
}

int beam_filename_patterns_match(const char *name,const char *patterns)
{
    char part[64];
    const char *p=patterns;
    int any=0;
    if (!name || !patterns || !*patterns) return 1;
    while (*p) {
        unsigned int n=0;
        while (*p==' ' || *p=='\t' || *p==',' || *p==';') ++p;
        while (*p && *p!=',' && *p!=';') {
            if (n+1<sizeof(part)) part[n++]=*p;
            ++p;
        }
        while (n && (part[n-1]==' ' || part[n-1]=='\t')) --n;
        if (n) {
            part[n]=0;any=1;
            if (glob_match(part,name)) return 1;
        }
    }
    return !any;
}

int beam_path_is_excluded(const char *path,
                          const char excluded[][BEAM_MAX_PATH],int count)
{
    int i;
    if (!path || !excluded || count<1) return 0;
    for (i=0;i<count;i++) {
        unsigned int n=(unsigned int)strlen(excluded[i]),j;
        while(n>1 && excluded[i][n-1]=='/')--n;
        if(!n)continue;
        for(j=0;j<n && path[j];j++)if(lower_char((unsigned char)path[j])!=lower_char((unsigned char)excluded[i][j]))break;
        if(j==n && (!path[n] || path[n]=='/' || excluded[i][n-1]==':'))return 1;
    }
    return 0;
}

int beam_category_query(int category,const char *query,char *out,unsigned int cap)
{
    static const char *prefixes[]={"","app:","file:","drawer:","plugin:"};
    const char *text;unsigned int a,b;
    if(category<0 || category>4 || !query || !out || !cap)return 0;
    beam_search_scope_parse(query,&text);
    a=(unsigned int)strlen(prefixes[category]);b=(unsigned int)strlen(text);
    if(a+b>=cap)return 0;
    /* Caller may use the same buffer for input and output. */
    memmove(out+a,text,b+1);memcpy(out,prefixes[category],a);return 1;
}

int beam_saved_search_valid(const char *query)
{
    const char *text,*p;int scope;
    if(!query || !*query || strlen(query)>BEAM_QUERY_LEN)return 0;
    for(p=query;*p;p++)if((unsigned char)*p<32 || (unsigned char)*p>126)return 0;
    while(*query==' ')query++;
    if(!*query)return 0;
    scope=beam_search_scope_parse(query,&text);
    if(scope==BEAM_SCOPE_PLUGIN || scope==BEAM_SCOPE_HEALTH || scope==BEAM_SCOPE_SCAN_FAILURES)return 0;
    if(scope==BEAM_SCOPE_ALL) {
        if(!((*query>='a' && *query<='z') || (*query>='A' && *query<='Z') || (*query>='0' && *query<='9')))return 0;
        if(strchr(query,':') || prefix(query,"restart ") || prefix(query,"shell "))return 0;
    }
    if(scope==BEAM_SCOPE_GAME && strlen(text)==6 && prefix(text,"random"))return 0;
    return 1;
}
static int saved_encode(const char *text,char *out,unsigned int cap,unsigned int *used)
{
    static const char hex[]="0123456789ABCDEF";
    const unsigned char *p=(const unsigned char *)text;
    for(;*p;p++) {
        int escape=*p=='%' || *p=='~' || *p=='|' || *p=='*' || *p=='"';
        if(*p<32 || *p>126 || *used+(escape?3U:1U)>=cap)return 0;
        if(escape){out[(*used)++]='%';out[(*used)++]=hex[*p>>4];out[(*used)++]=hex[*p&15];}
        else out[(*used)++]=(char)*p;
    }
    out[*used]=0;return 1;
}
static int saved_hex(int c)
{return c>='0' && c<='9'?c-'0':c>='A' && c<='F'?c-'A'+10:c>='a' && c<='f'?c-'a'+10:-1;}
static int saved_decode(const char *text,unsigned int length,char *out,unsigned int cap)
{
    unsigned int i,n=0;
    for(i=0;i<length;i++) {
        int c=(unsigned char)text[i];
        if(c=='%') {
            int a,b;if(i+2>=length)return 0;
            a=saved_hex((unsigned char)text[++i]);b=saved_hex((unsigned char)text[++i]);
            if(a<0 || b<0)return 0;
            c=a*16+b;
        }
        if(c<32 || c>126 || n+1>=cap)return 0;
        out[n++]=(char)c;
    }
    out[n]=0;return n>0;
}
int beam_saved_search_make(const char *name,const char *query,char *out,unsigned int cap)
{
    unsigned int n=7;
    if(!name || !*name || strlen(name)>=BEAM_MAX_NAME || !beam_saved_search_valid(query) || !out || cap<9)return 0;
    strcpy(out,"SEARCH:");
    if(!saved_encode(name,out,cap,&n) || n+1>=cap)return 0;
    out[n++]='~';out[n]=0;
    return saved_encode(query,out,cap,&n);
}
int beam_saved_search_parse(const char *path,char *name,unsigned int name_cap,char *query,unsigned int query_cap)
{
    const char *separator;char decoded_name[BEAM_MAX_NAME],decoded_query[BEAM_QUERY_LEN+1];
    if(!path || strncmp(path,"SEARCH:",7) || !(separator=strchr(path+7,'~')) || strchr(separator+1,'~'))return 0;
    if(!saved_decode(path+7,(unsigned int)(separator-path-7),decoded_name,sizeof(decoded_name)) ||
       !saved_decode(separator+1,(unsigned int)strlen(separator+1),decoded_query,sizeof(decoded_query)) ||
       !beam_saved_search_valid(decoded_query) || !name || !query || strlen(decoded_name)>=name_cap || strlen(decoded_query)>=query_cap)return 0;
    strcpy(name,decoded_name);strcpy(query,decoded_query);return 1;
}

/* Atomic pending-model edit; no persistence and no group/order changes. */
#include "favorites.h"
int beam_saved_search_edit(struct BeamFavorites *favorites,int index,const char *name,const char *query)
{
    char path[BEAM_MAX_PATH],old_name[BEAM_MAX_NAME],old_query[BEAM_QUERY_LEN+1];
    int i;
    if(!favorites || favorites->count>BEAM_FAVORITES_CAP || index<0 || index>=favorites->count ||
       !beam_saved_search_parse(favorites->paths[index],old_name,sizeof(old_name),old_query,sizeof(old_query)) ||
       !beam_saved_search_make(name,query,path,sizeof(path)))return 0;
    for(i=0;i<favorites->count;i++)if(i!=index &&
       beam_saved_search_parse(favorites->paths[i],old_name,sizeof(old_name),old_query,sizeof(old_query))) {
        const char *a=name,*b=old_name;
        while(*a && *b && lower_char((unsigned char)*a)==lower_char((unsigned char)*b)){++a;++b;}
        if(!*a && !*b)return 0;
    }
    strcpy(favorites->paths[index],path);return 1;
}
