#include "install_notifications.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const char *path="build/notification-defaults-test.cfg";
static void put(const char *file,const char *value){FILE *f=fopen(file,"wb");assert(f);assert(fputs(value,f)>=0);assert(!fclose(f));}
static void expect(const char *value){char data[4096];FILE *f=fopen(path,"rb");size_t n;assert(f);n=fread(data,1,sizeof(data)-1,f);data[n]=0;assert(!ferror(f));fclose(f);assert(!strcmp(data,value));}
int main(void)
{
 put(path,"# User comment\nTHIRD_PARTY=keep");assert(beam_install_notification_default(path,1));expect("# User comment\nTHIRD_PARTY=keep\nAMINOTIS=YES\n");
 assert(beam_install_notification_default(path,0));expect("# User comment\nTHIRD_PARTY=keep\nAMINOTIS=YES\n");
 put(path,"# AMINOTIS=YES\n  aMiNoTiS \t= NO\nUNKNOWN=kept\n");assert(beam_install_notification_default(path,1));expect("# AMINOTIS=YES\n  aMiNoTiS \t= NO\nUNKNOWN=kept\n");
 put(path,"# AMINOTIS=YES\n");assert(beam_install_notification_default(path,0));expect("# AMINOTIS=YES\nAMINOTIS=NO\n");
 put(path,"KEEP=original\n");put("build/notification-defaults-test.cfg.notify-new","occupied");assert(!beam_install_notification_default(path,1));expect("KEEP=original\n");remove("build/notification-defaults-test.cfg.notify-new");
 put("build/notification-defaults-test.cfg.notify-old","recovery backup");assert(!beam_install_notification_default(path,1));expect("KEEP=original\n");remove("build/notification-defaults-test.cfg.notify-old");
 {FILE *f=fopen(path,"wb");int i;assert(f);fputs("# ",f);for(i=0;i<4096;i++)fputc('x',f);fputs("\n  AMINOTIS = NO\n",f);fclose(f);assert(beam_install_notification_default(path,1));}
 remove(path);assert(!beam_install_notification_default(path,1));
 puts("Notification defaults: presence/absence, explicit choices, comments, long lines and collision safety: PASS");return 0;
}
