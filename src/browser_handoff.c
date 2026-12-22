/* Follow the user's OpenURL profile, with acknowledged native ARexx delivery. */
#include "browser_handoff.h"
#include "browser_command.h"
#include <exec/execbase.h>
#include <exec/memory.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#define OpenURLBase BeamBrowserOpenURLBase
#include <libraries/openurl.h>
#include <proto/openurl.h>
#define RexxSysBase BeamBrowserRexxSysBase
#include <proto/rexxsyslib.h>
#include "rexx_message.h"

#include <stdio.h>
#include <string.h>
struct Library *BeamBrowserOpenURLBase;
struct RxsLib *BeamBrowserRexxSysBase;
/* A timed-out receiver still owns its packet. One passive public reply port
   bounds outstanding work and never signals a task which has since exited. */
static struct MsgPort *pending_port;
static struct RexxMsg *pending_message;
static int reap(void)
{
    if(!pending_message)return 1;
    if(!GetMsg(pending_port))return 0;
    if(!pending_message->rm_Result1 && pending_message->rm_Result2)
        DeleteArgstring((UBYTE *)pending_message->rm_Result2);
    beam_rexx_message_delete(pending_message);FreeVec(pending_port);
    pending_message=NULL;pending_port=NULL;return 1;
}
void beam_browser_cleanup(void)
{
    if(!pending_message)return;
    BeamBrowserRexxSysBase=(struct RxsLib *)OpenLibrary("rexxsyslib.library",0);
    if(BeamBrowserRexxSysBase){reap();CloseLibrary((struct Library *)BeamBrowserRexxSysBase);BeamBrowserRexxSysBase=NULL;}
    /* If no reply arrived, leave only public allocations, without a signal or
       any pointers into plugin code. Never free a receiver-owned message. */
}
static int folded(int c){return c>='A' && c<='Z'?c+32:c;}
static int port_name(const char *base,char *out,unsigned int cap)
{
    struct List *ports=&((struct ExecBase *)SysBase)->PortList;struct Node *node;
    unsigned int length=(unsigned int)strlen(base),best=0xffffffffUL;int found=0;
    Forbid();
    for(node=ports->lh_Head;node->ln_Succ;node=node->ln_Succ)if(node->ln_Name){
        const char *name=node->ln_Name;unsigned int i=0,number=0;
        while(i<length && name[i] && (folded((unsigned char)name[i])==folded((unsigned char)base[i])))i++;
        if(i!=length)continue;
        if(!name[i])number=0;
        else{
            if(name[i++]!='.' || name[i]<'0' || name[i]>'9')continue;
            while(name[i]>='0' && name[i]<='9' && number<100000U)number=number*10U+(unsigned int)(name[i++]-'0');
            if(name[i] || number>=100000U)continue;
        }
        if(number<best && strlen(name)<cap){strcpy(out,name);best=number;found=1;}
    }
    Permit();return found;
}
static LONG send_command(struct BeamCommandJob *job,const char *port,const char *command,unsigned int limit)
{
    struct MsgPort *target;unsigned int ticks;LONG result;
    if(job->cancelled || (SetSignal(0,0)&SIGBREAKF_CTRL_C)){job->cancelled=1;job->notice_id=BEAM_BROWSER_CANCELLED;strcpy(job->notice,"Browser wait cancelled.");return 32;}
    if(!reap()){job->notice_id=BEAM_BROWSER_PENDING;strcpy(job->notice,"An earlier browser request is still awaiting a reply.");return 31;}
    pending_port=beam_browser_allocation_allowed()?AllocVec(sizeof(*pending_port),MEMF_PUBLIC|MEMF_CLEAR):NULL;
    if(!pending_port)return 20;
    pending_port->mp_Node.ln_Type=NT_MSGPORT;pending_port->mp_Flags=PA_IGNORE;
    NewList(&pending_port->mp_MsgList);
    pending_message=beam_browser_allocation_allowed()?beam_rexx_message_create(pending_port,command,1):NULL;
    if(!pending_message){FreeVec(pending_port);pending_port=NULL;return 20;}
    Forbid();target=FindPort((STRPTR)port);if(target)PutMsg(target,(struct Message *)pending_message);Permit();
    if(!target){beam_rexx_message_delete(pending_message);FreeVec(pending_port);pending_port=NULL;pending_message=NULL;
        job->notice_id=BEAM_BROWSER_CLOSED;strcpy(job->notice,"The browser closed before delivery. Try again.");return 30;}
    for(ticks=0;ticks<limit;ticks++){
        /* Examine the queue without consuming it; reap owns all destruction. */
        Forbid();result=pending_port->mp_MsgList.lh_Head->ln_Succ!=NULL;Permit();
        if(result){result=pending_message->rm_Result1;reap();return result;}
        if(job->cancelled || (SetSignal(0,0)&SIGBREAKF_CTRL_C)){
            job->cancelled=1;job->notice_id=BEAM_BROWSER_CANCELLED;strcpy(job->notice,"Browser wait cancelled. The request may still be opening.");return 32;}
        Delay(1);
    }
    job->notice_id=BEAM_BROWSER_TIMEOUT;strcpy(job->notice,"Browser did not reply. The request may still be opening.");return 31;
}
LONG beam_browser_execute(struct BeamCommandJob *job)
{
    struct URL_Prefs *prefs;struct URL_BrowserNode *browser;
    struct TagItem tags[]={{URL_GetPrefs_Mode,URL_GetPrefs_Mode_InUse},{TAG_DONE,0}};
    char port[64],commands[3][512];int count=0,i,found=0;LONG result=20;
    /* Explicit custom tools retain their own behavior. */
    if(!beam_browser_is_openurl(job->tool))return beam_command_execute(job);
    if(job->cancelled){job->notice_id=BEAM_BROWSER_CANCELLED;strcpy(job->notice,"Browser wait cancelled.");return 32;}
    if(pending_message){
        BeamBrowserRexxSysBase=(struct RxsLib *)OpenLibrary("rexxsyslib.library",0);
        if(!BeamBrowserRexxSysBase)return 20;
        i=reap();CloseLibrary((struct Library *)BeamBrowserRexxSysBase);BeamBrowserRexxSysBase=NULL;
        if(!i){job->notice_id=BEAM_BROWSER_PENDING;strcpy(job->notice,"An earlier browser request is still awaiting a reply.");return 31;}
    }
    BeamBrowserOpenURLBase=OpenLibrary(OPENURLNAME,7);
    if(!BeamBrowserOpenURLBase)return beam_command_execute(job);
    prefs=URL_GetPrefsA(tags);
    if(prefs && prefs->up_Version==PREFS_VERSION){
        int examined=0;
        for(browser=(struct URL_BrowserNode *)prefs->up_BrowserList.mlh_Head;
            browser->ubn_Node.mln_Succ && examined++<128;browser=(struct URL_BrowserNode *)browser->ubn_Node.mln_Succ){
            if((browser->ubn_Flags&UNF_DISABLED) || !browser->ubn_Path[0] ||
               !memchr(browser->ubn_Port,0,sizeof(browser->ubn_Port)) || !browser->ubn_Port[0] ||
               !port_name(browser->ubn_Port,port,sizeof(port)))continue;
            found=1;
            {const char *pattern;
            if(!memchr(browser->ubn_OpenURLWCmd,0,sizeof(browser->ubn_OpenURLWCmd))){
                job->notice_id=BEAM_BROWSER_PROFILE;strcpy(job->notice,"Set a new-tab command for this browser in OpenURL Prefs.");break;
            }
            pattern=beam_browser_template(port,browser->ubn_OpenURLWCmd);
            if(!beam_browser_expand(pattern,job->url,commands[2],sizeof(commands[2]))){
                job->notice_id=BEAM_BROWSER_PROFILE;strcpy(job->notice,"Set a new-tab command for this browser in OpenURL Prefs.");break;
            }
            }
            if(prefs->up_DefShow && memchr(browser->ubn_ShowCmd,0,sizeof(browser->ubn_ShowCmd)) && browser->ubn_ShowCmd[0] &&
               beam_browser_expand(browser->ubn_ShowCmd,job->url,commands[count],sizeof(commands[count])))count++;
            if(prefs->up_DefBringToFront && memchr(browser->ubn_ToFrontCmd,0,sizeof(browser->ubn_ToFrontCmd)) && browser->ubn_ToFrontCmd[0] &&
               beam_browser_expand(browser->ubn_ToFrontCmd,job->url,commands[count],sizeof(commands[count])))count++;
            if(count!=2)strcpy(commands[count],commands[2]);
            count++;break;
        }
    }
    if(prefs)URL_FreePrefsA(prefs,NULL);
    CloseLibrary(BeamBrowserOpenURLBase);BeamBrowserOpenURLBase=NULL;
    if(!found)return beam_command_execute(job);
    if(job->notice[0])return 33;
    BeamBrowserRexxSysBase=(struct RxsLib *)OpenLibrary("rexxsyslib.library",0);
    if(!BeamBrowserRexxSysBase){job->notice_id=BEAM_BROWSER_UNAVAILABLE;strcpy(job->notice,"ARexx is unavailable. Check the browser setup.");return 20;}
    for(i=0;i<count;i++){
        result=send_command(job,port,commands[i],i==count-1?1500U:250U);
        if(job->notice[0])break;
        /* Optional show/front commands may be unsupported; the article's
           command is mandatory and its result is always checked. */
    }
    if(!job->notice[0]){
        if(!result){job->notice_id=BEAM_BROWSER_SENT;strcpy(job->notice,"Article sent to the existing browser.");}
        else{job->notice_id=BEAM_BROWSER_REJECTED;snprintf(job->notice,sizeof(job->notice),"Browser rejected request (code %ld). Check OpenURL Prefs.",result);}
    }
    CloseLibrary((struct Library *)BeamBrowserRexxSysBase);BeamBrowserRexxSysBase=NULL;return result;
}
