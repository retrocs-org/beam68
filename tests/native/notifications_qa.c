/* Local test service; no user service or network is started. */
#include <exec/ports.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>
#include "notifications.h"
#include "../../src/aminotis_sdk/aminotis_wire.h"
static unsigned long tick;
static void qa_stamp(struct DateStamp *stamp)
{memset(stamp,0,sizeof(*stamp));stamp->ds_Tick=tick;}
#undef DateStamp
#define DateStamp(stamp) qa_stamp(stamp)
#include "../../src/notifications.c"
#undef DateStamp
static int failures;
static void check(int ok,const char *label)
{printf("%s: %s\n",ok?"PASS":"FAIL",label);fflush(stdout);if(!ok)failures++;}
static struct MsgPort *service;
static int queued(void)
{return service->mp_MsgList.lh_Head->ln_Succ!=NULL;}
static struct ANMessage *request(void)
{struct ANMessage *m;Forbid();m=(struct ANMessage *)GetMsg(service);Permit();return m;}
static void reply(struct ANMessage *m,int valid)
{
 Forbid();m->phase=AN_REPLIED;m->response.result=AN_OK;
 if(!valid)m->version++;
 ReplyMsg(&m->message);Permit();beam_notifications_poll();
}
int main(void)
{
 struct ANMessage *m;struct Message blockers[AN_QUEUE_LIMIT];int i;char too_long[514];
 memset(too_long,'x',sizeof(too_long)-1);too_long[513]=0;
 check(!beam_notifications_post(1,0,"Title","Body") && !state,"Disabled notifications allocate nothing");
 Forbid();service=FindPort(AN_PORT);Permit();
 if(service){puts("FAIL: isolated guest already has an AmiNotis service");return 20;}
 beam_notifications_enable(1);check(state!=NULL,"Enable optional adapter");
 check(beam_notifications_post(1,0,"Title","Body") && !beam_notifications_busy(),"Absent service drops immediately without waiting");
 beam_notifications_close();service=CreateMsgPort();if(!service)return 20;
 service->mp_Node.ln_Name=(char *)AN_PORT;Forbid();AddPort(service);Permit();
 beam_notifications_enable(1);
 check(!beam_notifications_post(0,0,"Title","Body") && !beam_notifications_post(1,0,too_long,"Body") && !beam_notifications_post(1,0,"Title",too_long),"Invalid payloads rejected");
 check(beam_notifications_post(1,0,"Download complete","Archive.lha"),"Download event queued asynchronously");
 m=request();check(m && m->request.operation==AN_POST && !strcmp(m->request.event.source,"Aminet") && !strcmp(m->request.event.title,"Download complete") && m->request.event.severity==AN_INFO && !(m->request.flags&AN_ATTENTION),"Download payload and ordinary service policy");
 if(m)reply(m,1);
 check(!beam_notifications_busy() && !beam_notifications_post(1,0,"Again","Same event"),"Reply cleanup and duplicate suppression");
 check(beam_notifications_index(1,1,"Index incomplete","Unreadable drawer"),"Index serial has its own event namespace");
 m=request();check(m && !strcmp(m->request.event.source,"Indexing") && m->request.event.severity==AN_ERROR,"Index failure payload");if(m)reply(m,0);
 check(!beam_notifications_busy(),"Malformed service reply safely discarded");
 memset(blockers,0,sizeof(blockers));Forbid();
 for(i=0;i<AN_QUEUE_LIMIT;i++)PutMsg(service,&blockers[i]);
 Permit();
 check(beam_notifications_post(200,0,"Busy","Retry later") && state->retry && !state->client.pending,"Busy service retains a bounded asynchronous retry");
 Forbid();for(i=0;i<AN_QUEUE_LIMIT;i++)GetMsg(service);Permit();tick+=5;beam_notifications_poll();
 m=request();check(m!=NULL,"Retry sends after the service queue clears");if(m)reply(m,1);

 for(i=0;i<5;i++)check(beam_notifications_post(10+i,0,"Queued","Bounded queue"),"Bounded pending notification accepted");
 check(!beam_notifications_post(99,0,"Overflow","Dropped"),"Queue overflow drops without blocking");
 tick+=101;beam_notifications_poll();check(!queued(),"SDK timeout cancels its queued service message");
 for(i=0;i<5;i++)beam_notifications_poll();
 check(!beam_notifications_busy(),"Expired queued events are not replayed");
 beam_notifications_post(100,1,"Failure","Pending");check(queued(),"Pending delivery exists before disabling");
 beam_notifications_enable(0);check(!state && !queued() && !beam_notifications_signal(),"Disable cancels pending and releases reply port");
 Forbid();RemPort(service);Permit();DeleteMsgPort(service);
 puts(failures?"AmiNotis adapter QA: FAIL":"AmiNotis adapter QA: PASS");return failures?20:0;
}
