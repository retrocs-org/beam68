#ifndef BEAM_QA_WINDOW_DRIVER_H
#define BEAM_QA_WINDOW_DRIVER_H
/* Test-only event delivery. Shared executable code remains loaded until the
   child task has disappeared. No DOS calls or allocations inside Forbid. */
#include <dos/dostags.h>
#include <exec/memory.h>
#include <intuition/intuitionbase.h>
#include <proto/dos.h>
#define QA_WINDOW_TASK "Beam68 window QA driver"
struct QAWindowAction {int gadget,code;const char *text;int integer;};
static struct {
 char title[100];struct QAWindowAction actions[5];int count;
 volatile int done,failed;struct Process *worker;
} qa_window_plan;
static void qa_window_trace(const char *text)
{
 BPTR f=Open((STRPTR)"AutoRun:window-driver.log",MODE_READWRITE);
 if(f){Seek(f,0,OFFSET_END);Write(f,(APTR)text,(LONG)strlen(text));Close(f);}
}
static LONG qa_window_worker(void)
{
 struct MsgPort *reply=CreateMsgPort();struct Window *previous=NULL;int step,ticks;
 char trace[200];
 snprintf(trace,sizeof(trace),"START %s count=%d\n",qa_window_plan.title,qa_window_plan.count);qa_window_trace(trace);
 if(!reply){qa_window_plan.failed=qa_window_plan.done=1;return 20;}
 for(step=0;step<qa_window_plan.count;step++){
  struct IntuiMessage *event=AllocVec(sizeof(*event),MEMF_PUBLIC|MEMF_CLEAR);
  int sent=0;char title[100]="";
  if(!event){qa_window_plan.failed=1;break;}
  for(ticks=0;ticks<1500 && !sent;ticks++){
   struct Screen *screen;struct Window *target=NULL,*window;struct Gadget *chosen=NULL;
   struct QAWindowAction *action=&qa_window_plan.actions[step];
   Forbid();
   for(screen=IntuitionBase->FirstScreen;screen && !target;screen=screen->NextScreen)
    for(window=screen->FirstWindow;window && !target;window=window->NextWindow)
     if(window->UserPort && (window==previous || (window->Title && !strcmp((char *)window->Title,qa_window_plan.title))))target=window;
   if(target){
    if(action->gadget)for(chosen=target->FirstGadget;chosen;chosen=chosen->NextGadget)
     if(chosen->GadgetID==action->gadget && !(chosen->GadgetType&GTYP_SYSGADGET))break;
    if(!action->gadget || chosen){
     if(action->text && chosen && chosen->SpecialInfo){
      struct StringInfo *info=(struct StringInfo *)chosen->SpecialInfo;
      if(info->MaxChars<=0 || strlen(action->text)>=(size_t)info->MaxChars)qa_window_plan.failed=1;
      else{strcpy((char *)info->Buffer,action->text);info->NumChars=(WORD)strlen(action->text);info->BufferPos=info->NumChars;info->LongInt=action->integer;}
     }
     event->ExecMessage.mn_Length=sizeof(*event);event->ExecMessage.mn_ReplyPort=reply;
     event->Class=action->gadget?IDCMP_GADGETUP:IDCMP_CLOSEWINDOW;
     event->IDCMPWindow=target;event->IAddress=chosen;event->Code=(UWORD)action->code;
     if(target->Title){strncpy(title,(char *)target->Title,sizeof(title)-1);title[sizeof(title)-1]=0;}
     previous=target;PutMsg(target->UserPort,(struct Message *)event);sent=1;
    }
   }
   Permit();
   if(!sent)Delay(1);
  }
  if(!sent){FreeVec(event);qa_window_plan.failed=1;qa_window_trace("FAIL target not found\n");break;}
  snprintf(trace,sizeof(trace),"SENT step=%d ticks=%d title=%s\n",step,ticks,title);qa_window_trace(trace);
  for(ticks=0;ticks<500;ticks++){if(GetMsg(reply))break;Delay(1);}
  if(ticks==500){
   /* The recipient still owns an unacknowledged message. Do not free it or
      leave a reply port that could signal a terminated task. */
   Forbid();reply->mp_Flags=PA_IGNORE;Permit();
   qa_window_plan.failed=qa_window_plan.done=1;qa_window_trace("FAIL no event reply\n");return 20;
  }
  FreeVec(event);qa_window_trace("REPLIED\n");Delay(1);
 }
 DeleteMsgPort(reply);qa_window_plan.done=1;return qa_window_plan.failed?20:0;
}
static int qa_window_start(const char *title,const struct QAWindowAction *actions,int count)
{
 int i;if(count<1 || count>5)return 0;
 memset(&qa_window_plan,0,sizeof(qa_window_plan));strncpy(qa_window_plan.title,title,sizeof(qa_window_plan.title)-1);
 for(i=0;i<count;i++)qa_window_plan.actions[i]=actions[i];
 qa_window_plan.count=count;
 qa_window_plan.worker=CreateNewProcTags(NP_Entry,(ULONG)qa_window_worker,NP_StackSize,16384UL,NP_Name,(ULONG)QA_WINDOW_TASK,TAG_DONE);
 return qa_window_plan.worker!=NULL;
}
static int qa_window_join(void)
{
 int ticks,alive=1,limit=qa_window_plan.count*2000+100;
 for(ticks=0;ticks<limit;ticks++){
  if(qa_window_plan.done){Forbid();alive=FindTask((STRPTR)QA_WINDOW_TASK)==(struct Task *)qa_window_plan.worker;Permit();if(!alive)break;}
  Delay(1);
 }
 return qa_window_plan.done && !alive && !qa_window_plan.failed;
}
#endif
