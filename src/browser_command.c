#include "browser_command.h"
#include <string.h>
static int fold(int c){return c>='A' && c<='Z'?c+32:c;}
static int named(const char *port,const char *name)
{
    while(*name && *port && fold((unsigned char)*port)==fold((unsigned char)*name)){port++;name++;}
    if(*name)return 0;
    if(!*port)return 1;
    if(*port++!='.' || *port<'0' || *port>'9')return 0;
    while(*port>='0' && *port<='9')port++;
    return !*port;
}
static int contains(const char *text,const char *word)
{
    const char *p,*w;
    for(;*text;text++){
        for(p=text,w=word;*p && *w && fold((unsigned char)*p)==fold((unsigned char)*w);p++,w++);
        if(!*w)return 1;
    }
    return 0;
}
const char *beam_browser_template(const char *port,const char *configured)
{
    if(!port)return configured;
    if(named(port,"NETSURF")){
        /* NEWTAB works on older native releases too. Preserve an explicit
           profile command, e.g. one adding ACTIVE on NetSurf 3.6 or newer. */
        if(configured && contains(configured,"OPEN ") && contains(configured,"NEWTAB"))return configured;
        return "OPEN \"%u\" NEWTAB";
    }
    if(named(port,"IBROWSE"))return "NEWBROWSER \"%u\"";
    if(named(port,"AMELINIUM") || named(port,"TACHYON"))return "NEWTAB \"%u\"";
    return configured;
}
int beam_browser_expand(const char *pattern,const char *url,char *out,unsigned int cap)
{
    unsigned int n=0;const char *part;
    if(!pattern || !url || !out || !cap)return 0;
    out[0]=0;
    while(*pattern){
        if(*pattern=='%'){
            pattern++;if(*pattern=='u')part=url;else if(*pattern=='p')part="Workbench";
            else if(*pattern=='%')part="%";else return 0;
            pattern++;
        }else{if(n+1>=cap)return 0;out[n++]=*pattern++;continue;}
        if(strlen(part)>=cap-n)return 0;
        strcpy(out+n,part);n+=(unsigned int)strlen(part);
    }
    out[n]=0;return n!=0;
}
int beam_browser_is_openurl(const char *tool)
{
    const char *name=tool,*p;
    if(!tool)return 0;
    for(p=tool;*p;p++)if(*p==':' || *p=='/')name=p+1;
    return named(name,"OpenURL") && !strchr(name,'.');
}
/* Recognize only the standard template. Custom flags/commands keep their
   existing semantics rather than being silently reinterpreted. */
int beam_browser_opener(const char *text,char *tool,unsigned int cap)
{
    const char *p=text;unsigned int n=0;int quoted;
    if(!text || !tool || cap<10)return 0;
    while(*p==' ' || *p=='\t')p++;
    quoted=*p=='"';if(quoted)p++;
    while(*p && (quoted?*p!='"':*p!=' ' && *p!='\t')){
        if(n+1>=cap || *p=='*' || *p=='`' || *p=='\r' || *p=='\n')return 0;
        tool[n++]=*p++;
    }
    tool[n]=0;if(quoted && *p++!='"')return 0;
    if(!beam_browser_is_openurl(tool))return 0;
    while(*p==' ' || *p=='\t')p++;
    if(strncmp(p,"\"{url}\"",7))return 0;
    p+=7;while(*p==' ' || *p=='\t')p++;
    if(*p){if(!named(p,"NEWWIN"))return 0;p+=6;}
    if(*p)return 0;
    if(!strchr(tool,':') && !strchr(tool,'/'))strcpy(tool,"C:OpenURL");
    return 1;
}
