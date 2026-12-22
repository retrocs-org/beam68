#ifndef BEAM_COMMAND_JOB_H
#define BEAM_COMMAND_JOB_H
#include <dos/dosextens.h>
enum BeamBrowserNotice { BEAM_BROWSER_NONE,BEAM_BROWSER_CANCELLED,BEAM_BROWSER_PENDING,BEAM_BROWSER_CLOSED,
    BEAM_BROWSER_TIMEOUT,BEAM_BROWSER_PROFILE,BEAM_BROWSER_UNAVAILABLE,BEAM_BROWSER_SENT,BEAM_BROWSER_REJECTED };
struct BeamCommandJob {
    struct Process *worker;
    volatile int done,cancelled;
    volatile LONG result;
    int notice_id;
    char tool[128],arguments[1600],name[64],url[256],notice[121];
};
/* One bounded command per caller process. The caller retains its code/data
   until poll reports completion, including after cancellation. */
int beam_command_start(struct BeamCommandJob *job,const char *tool,const char *arguments);
int beam_command_start_article(struct BeamCommandJob *job,const char *tool,const char *url);
LONG beam_command_execute(struct BeamCommandJob *job);
int beam_command_poll(struct BeamCommandJob *job,LONG *result);
void beam_command_cancel(struct BeamCommandJob *job);
void beam_command_close(struct BeamCommandJob *job);
#ifdef BEAM_BROWSER_QA
extern int beam_browser_fail_after;
int beam_browser_allocation_allowed(void);
#else
#define beam_browser_allocation_allowed() 1
#endif
#endif
