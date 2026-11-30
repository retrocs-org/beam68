#ifndef BEAM_NOTIFICATIONS_H
#define BEAM_NOTIFICATIONS_H
/* Optional, best-effort local AmiNotis producer. One task owns this adapter.
   No service launch, network I/O, GUI waiting or notification replay. */
void beam_notifications_enable(int enabled);
int beam_notifications_post(unsigned long serial,int failed,const char *title,const char *body);
int beam_notifications_index(unsigned long serial,int failed,const char *title,const char *body);
unsigned long beam_notifications_signal(void);
int beam_notifications_busy(void);
void beam_notifications_poll(void);
void beam_notifications_close(void);
#endif
