#include "install_update.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef ROOT
#define ROOT "build/update-fixture"
#endif
#define TARGET ROOT "/Beam68"
#ifndef SOURCE
#define SOURCE "build/update-source"
#endif
static void put(const char *p,const char *s){FILE *f=fopen(p,"wb");assert(f);assert(fputs(s,f)>=0);assert(!fclose(f));}
static int same(const char *p,const char *s){char b[80];FILE *f=fopen(p,"rb");size_t n;if(!f)return 0;n=fread(b,1,sizeof(b)-1,f);b[n]=0;fclose(f);return !strcmp(b,s);}
int main(void){int point;mkdir(ROOT,0700);put(SOURCE,"NEW");
 for(point=1;point<=5;point++){
  put(TARGET,"OLD");assert(beam_update_begin(ROOT));assert(!beam_update_begin(ROOT));beam_update_fail_at=point;
  assert(!beam_update_file(ROOT,SOURCE,TARGET));beam_update_fail_at=0;
  assert(beam_update_pending(ROOT) && beam_update_recover(ROOT) && same(TARGET,"OLD") && !beam_update_pending(ROOT));
 }
 assert(beam_update_begin(ROOT));assert(beam_update_file(ROOT,SOURCE,TARGET));assert(beam_update_commit(ROOT));assert(same(TARGET,"NEW"));assert(beam_update_recover(ROOT));
 put(TARGET,"OLD");assert(beam_update_begin(ROOT));assert(beam_update_file(ROOT,SOURCE,TARGET));put(TARGET,"USER EDIT");
 assert(beam_update_recover(ROOT) && same(TARGET,"OLD") && same(TARGET ".b68-c00","USER EDIT"));remove(TARGET ".b68-c00");
 assert(beam_update_begin(ROOT));assert(!beam_update_file(ROOT,SOURCE,ROOT "/../escape"));assert(!beam_update_file(ROOT,SOURCE,ROOT "/.Beam68Update"));assert(beam_update_recover(ROOT));
 assert(beam_update_begin(ROOT));assert(beam_update_watch(ROOT,TARGET));put(TARGET,"WATCHED EDIT");assert(beam_update_recover(ROOT) && same(TARGET,"OLD") && same(TARGET ".b68-c00","WATCHED EDIT"));remove(TARGET ".b68-c00");
 remove(TARGET);assert(beam_update_begin(ROOT));assert(beam_update_file(ROOT,SOURCE,TARGET));assert(beam_update_recover(ROOT));assert(access(TARGET,F_OK));
 put(TARGET,"OLD");assert(beam_update_begin(ROOT));assert(beam_update_file(ROOT,SOURCE,TARGET));
 {FILE *f=fopen(ROOT "/.Beam68Update","ab");assert(f);fputs("partial journal record",f);fclose(f);}
 assert(beam_update_recover(ROOT) && same(TARGET,"OLD"));
 put(TARGET,"OLD");assert(beam_update_begin(ROOT));assert(beam_update_watch(ROOT,TARGET));assert(beam_update_watch(ROOT,TARGET));
 assert(!remove(TARGET));assert(!mkdir(TARGET,0700));
 assert(beam_update_file(ROOT,SOURCE,TARGET "/new-file"));assert(beam_update_recover(ROOT) && same(TARGET,"OLD"));
 remove(TARGET);remove(SOURCE);assert(!rmdir(ROOT));puts("Update journal: five interruption points, commit, conflicts, watches, path guards and partial record recovery: PASS");return 0;}
