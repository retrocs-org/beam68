#ifndef BEAM_INSTALL_NOTIFICATIONS_H
#define BEAM_INSTALL_NOTIFICATIONS_H
/* Initialize only a missing AMINOTIS key. Preserve explicit choices and all
   unrelated bytes; caller decides whether these are newly created settings. */
int beam_install_notification_default(const char *path,int service_running);
#endif
