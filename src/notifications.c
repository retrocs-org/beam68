#include "notifications.h"
#include "aminotis_sdk/aminotis.h"
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>
#define QUEUE_CAP 4
struct NoticeState {
 struct ANClient client;
 struct ANRequest queue[QUEUE_CAP];
 struct ANResponse response;
 unsigned long sent_at,attempt_at,queued_at[QUEUE_CAP],instance;
 unsigned long seen_serial[8];int seen_failed[8],seen_kind[8],seen_count,seen_next;
 int head,count,retry;
};
static struct NoticeState *state;
static unsigned long now_ticks(void)
{
 struct DateStamp d;DateStamp(&d);
 return (unsigned long)d.ds_Days*4320000UL+(unsigned long)d.ds_Minute*3000UL+(unsigned long)d.ds_Tick;
}
void beam_notifications_close(void)
{if(state){an_close(&state->client);FreeVec(state);state=NULL;}}
void beam_notifications_enable(int enabled)
{
 if(!enabled){beam_notifications_close();return;}
 if(!state){state=AllocVec(sizeof(*state),MEMF_PUBLIC|MEMF_CLEAR);if(state)state->instance=now_ticks()^(unsigned long)FindTask(NULL);}
}
unsigned long beam_notifications_signal(void)
{return state && state->client.reply?1UL<<state->client.reply->mp_SigBit:0UL;}
int beam_notifications_busy(void)
{return state && (state->count || state->client.pending);}
void beam_notifications_poll(void)
{
 unsigned long now;int result;
 if(!state)return;
 now=now_ticks();
 if(state->client.pending){
  if(!an_receive(&state->client,&state->response)){
   if((unsigned long)(now-state->sent_at)<100UL)return;
   an_close(&state->client); /* SDK atomically cancels its owned queue node. */
  }
 }
 if(!state->count)return;
 if(state->retry && (unsigned long)(now-state->attempt_at)<5UL)return;
 if((unsigned long)(now-state->queued_at[state->head])>=100UL)result=AN_UNAVAILABLE;
 else result=an_submit(&state->client,&state->queue[state->head]);
 state->attempt_at=now;
 if(result==AN_BUSY){state->retry=1;return;}
 state->retry=0;state->head=(state->head+1)%QUEUE_CAP;state->count--;
 if(result==AN_OK)state->sent_at=now;
}
static int post(int indexing,unsigned long serial,int failed,const char *title,const char *body)
{
 struct ANRequest *request;int i,at;
 if(!state || !serial || !title || !body || strlen(title)>80 || strlen(body)>512 || state->count==QUEUE_CAP)return 0;
 for(i=0;i<state->seen_count;i++)if(state->seen_serial[i]==serial && state->seen_failed[i]==!!failed && state->seen_kind[i]==indexing)return 0;
 at=(state->head+state->count)%QUEUE_CAP;request=&state->queue[at];an_request(request,AN_POST);
 strcpy(request->event.app,"Beam68");strcpy(request->event.name,"Beam68");strcpy(request->event.source,indexing?"Indexing":"Aminet");
 snprintf(request->event.event,sizeof(request->event.event),"%s-%08lx-%08lx",indexing?"index":"download",state->instance,serial);
 strcpy(request->event.title,title);strcpy(request->event.body,body);request->event.severity=failed?AN_ERROR:AN_INFO;
 state->queued_at[at]=now_ticks();state->count++;
 state->seen_serial[state->seen_next]=serial;state->seen_failed[state->seen_next]=!!failed;state->seen_kind[state->seen_next]=indexing;
 state->seen_next=(state->seen_next+1)%8;if(state->seen_count<8)state->seen_count++;
 beam_notifications_poll();return 1;
}

int beam_notifications_post(unsigned long serial,int failed,const char *title,const char *body)
{return post(0,serial,failed,title,body);}
int beam_notifications_index(unsigned long serial,int failed,const char *title,const char *body)
{return post(1,serial,failed,title,body);}
