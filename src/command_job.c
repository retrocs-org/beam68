#include "command_job.h"
#include "browser_handoff.h"
#include <dos/dostags.h>
#include <exec/execbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>
static struct BeamCommandJob *active_job;
#ifdef BEAM_BROWSER_QA
int beam_browser_fail_after=-1;
int beam_browser_allocation_allowed(void)
{
    if(beam_browser_fail_after==0)return 0;
    if(beam_browser_fail_after>0)--beam_browser_fail_after;
    return 1;
}
#endif
/* Inspect identity, not the task name: a command may rename its own task. */
static int worker_alive(const struct Task *task)
{
    const struct ExecBase *exec=(const struct ExecBase *)SysBase;
    struct Node *node;int i;const struct List *lists[]={&exec->TaskReady,&exec->TaskWait};
    if(exec->ThisTask==task)return 1;
    for(i=0;i<2;i++)for(node=lists[i]->lh_Head;node->ln_Succ;node=node->ln_Succ)
        if((const struct Task *)node==task)return 1;
    return 0;
}
LONG beam_command_execute(struct BeamCommandJob *job)
{
    BPTR file=Lock((STRPTR)job->tool,ACCESS_READ),directory=0,previous=0;
    BPTR segment;
    if(file){directory=ParentDir(file);UnLock(file);}
    if(directory)previous=SetProgramDir(directory);
    segment=LoadSeg((STRPTR)job->tool);
    LONG result=20;
    if(segment) {
        if(!job->cancelled)result=RunCommand(segment,65536UL,(STRPTR)job->arguments,(LONG)strlen(job->arguments));
        FindTask(NULL)->tc_Node.ln_Name=(STRPTR)job->name;
        UnLoadSeg(segment);
    }
    if(directory){SetProgramDir(previous);UnLock(directory);}
    return result;
}
static LONG command_worker(void)
{
    struct BeamCommandJob *job=active_job;
    job->result=job->url[0]?beam_browser_execute(job):beam_command_execute(job);job->done=1;return 0;
}
static int command_start(struct BeamCommandJob *job,const char *tool,const char *arguments,const char *url)
{
    if(!job || job->worker || active_job || !tool || !*tool || !arguments ||
       strlen(tool)>=sizeof(job->tool) || strlen(arguments)+2>sizeof(job->arguments))return 0;
    memset(job,0,sizeof(*job));strcpy(job->tool,tool);strcpy(job->arguments,arguments);
    strcat(job->arguments,"\n");if(url)strcpy(job->url,url);
    snprintf(job->name,sizeof(job->name),"Beam68 URL command %lx",(unsigned long)job);
    active_job=job;
    job->worker=beam_browser_allocation_allowed()?CreateNewProcTags(NP_Entry,(ULONG)command_worker,NP_StackSize,16384UL,
        NP_Name,(ULONG)job->name,NP_Cli,TRUE,NP_CommandName,(ULONG)job->tool,
        NP_WindowPtr,(ULONG)-1,TAG_DONE):NULL;
    if(!job->worker){active_job=NULL;return 0;}
    return 1;
}
int beam_command_start(struct BeamCommandJob *job,const char *tool,const char *arguments)
{return command_start(job,tool,arguments,NULL);}
int beam_command_start_article(struct BeamCommandJob *job,const char *tool,const char *url)
{
    char arguments[300];
    if(!url || strlen(url)>=sizeof(job->url) || strpbrk(url,"\"\r\n") ||
       (strncmp(url,"https://",8) && strncmp(url,"http://",7)))return 0;
    snprintf(arguments,sizeof(arguments),"\"%s\" NEWWIN",url);
    return command_start(job,tool,arguments,url);
}
int beam_command_poll(struct BeamCommandJob *job,LONG *result)
{
    int alive;
    if(!job || !job->worker)return 0;
    Forbid();alive=worker_alive((struct Task *)job->worker);Permit();
    if(alive)return 0;
    if(result)*result=job->done?job->result:20;
    job->worker=NULL;active_job=NULL;
    return 1;
}
void beam_command_cancel(struct BeamCommandJob *job)
{
    if(!job || !job->worker)return;
    job->cancelled=1;
    Forbid();
    if(!job->done && worker_alive((struct Task *)job->worker))Signal((struct Task *)job->worker,SIGBREAKF_CTRL_C);
    Permit();
}
void beam_command_close(struct BeamCommandJob *job)
{
    if(!job || !job->worker)return;
    beam_command_cancel(job);
    while(!beam_command_poll(job,NULL))Delay(1);
}
