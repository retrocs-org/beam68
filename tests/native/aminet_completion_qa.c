/* Native fixture transfers: no network, external installer or viewer launches. */
#include <exec/types.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>
#define BEAM_AMINET_QA
#define main plugin_main
#include "../../Plugins/AminetBrowser/AminetBrowser.c"
#undef main
static char qa_root[160],qa_dir[200];
static int fetches,opens,choices,mode,retries,fail_first,resume_seen,keep_seen,restart_seen;
int beam_aminet_qa_ask(const struct EasyStruct *p)
{
 if(!strcmp(p->es_GadgetFormat,"Discard|Cancel"))return mode==9?1:0;
 if(!strcmp(p->es_GadgetFormat,"Download|Cancel"))return mode==3?0:1;
 if(!strcmp(p->es_GadgetFormat,"Resume|Keep partial|Discard")){keep_seen++;return mode==7?2:1;}
 if(!strcmp(p->es_GadgetFormat,"Resume|Restart|Cancel")){if(mode==8){restart_seen++;return 2;}return 1;}
 if(!strcmp(p->es_GadgetFormat,"Retry|Close")){++retries;return mode==5?0:1;}
 if(strstr(p->es_GadgetFormat,"Open drawer")){++choices;return choices<4?choices:0;}
 return 0;
}
int beam_aminet_qa_open(const char *path)
{if(!path||!*path)return 0;++opens;return 1;}
int beam_aminet_fetch(const char *remote,const char *destination,unsigned long limit,unsigned long seconds,int length,int (*callback)(unsigned long,unsigned long),char *error,unsigned int cap)
{
 FILE *file;(void)limit;(void)seconds;(void)length;(void)callback;++fetches;
 file=fopen(destination,"wb");if(!file)return 0;
 if(strstr(remote,".readme"))fputs("Short: Fixture package\nInstallation instructions.\n",file);
 else fputs(mode==4?"<html>":"xx-lh5-",file);
 fclose(file);
 if(mode==5){char existing[240];strcpy(existing,qa_dir);AddPart(existing,"Fixture.lha",sizeof(existing));file=fopen(existing,"wb");if(file){fputs("KEEP",file);fclose(file);}}
 if(mode==2){cancelled=1;return 0;}
 if(fail_first && fetches==1){beam_plugin_copy(error,"Fixture interruption",cap);return 0;}
 return 1;
}
int beam_aminet_fetch_resume(const char *remote,const char *destination,unsigned long limit,unsigned long seconds,int (*callback)(unsigned long,unsigned long),char *error,unsigned int cap)
{
 struct BeamAminetPartial state;int resumed=beam_aminet_partial_load(remote,destination,&state),ok;
 if(resumed)resume_seen++;
 ok=beam_aminet_fetch(remote,destination,limit,seconds,1,callback,error,cap);
 if((mode==6 || mode==7) && fetches==1) {
  FILE *file=fopen(destination,"wb");if(!file)return 0;fputs("xx-",file);fclose(file);
  state.offset=3;state.total=7;state.hash=beam_aminet_partial_hash(2166136261UL,(const unsigned char *)"xx-",3);strcpy(state.etag,"\"fixture\"");
  if(!beam_aminet_partial_save(remote,destination,&state))return 0;
  beam_plugin_copy(error,"Fixture interruption",cap);return 0;
 }
 if(ok)beam_aminet_partial_forget(destination);
 return ok;
}
static int settings(const char *child)
{
 BPTR dir;FILE *f;
 strcpy(qa_dir,qa_root);AddPart(qa_dir,(STRPTR)child,sizeof(qa_dir));dir=CreateDir(qa_dir);if(!dir)return 0;UnLock(dir);
 dir=CreateDir("ENVARC:Beam68");if(dir)UnLock(dir);dir=CreateDir("ENVARC:Beam68/Plugins");if(dir)UnLock(dir);
 f=fopen("ENVARC:Beam68/Plugins/AminetBrowser.cfg","wb");if(!f)return 0;
 fprintf(f,"DOWNLOAD_DIR=%s\n",qa_dir);if(fclose(f))return 0;
 dir=CreateDir("ENV:Beam68");if(dir)UnLock(dir);dir=CreateDir("ENV:Beam68/Plugins");if(dir)UnLock(dir);
 f=fopen("ENV:Beam68/Plugins/AminetBrowser.cfg","wb");if(!f)return 0;
 fprintf(f,"DOWNLOAD_DIR=%s/success\n",qa_root);return fclose(f)==0;
}
static int clean_count(void)
{
 BPTR lock=Lock(qa_dir,ACCESS_READ);struct FileInfoBlock *fib;int count=0;
 if(!lock)return -1;
 fib=AllocDosObject(DOS_FIB,NULL);if(!fib){UnLock(lock);return -1;}
 if(Examine(lock,fib))while(ExNext(lock,fib)){if(fib->fib_DirEntryType>0)count+=100;else ++count;}
 FreeDosObject(DOS_FIB,fib);UnLock(lock);return count;
}
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 20;}}while(0)
static int qa_run(int argc,char **argv)
{
 (void)argc;(void)argv;
 BPTR dir;int i;FILE *f;char target[240],data[8];
 for(i=0;i<100;++i){sprintf(qa_root,"T:Beam68CompletionQA%02d",i);dir=CreateDir(qa_root);if(dir)break;}
 CHECK(dir!=0);UnLock(dir);
 CHECK(settings("success"));fail_first=1;
 CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0);
 CHECK(fetches==3&&retries==1&&opens==3&&choices==4&&clean_count()==2);
 strcpy(target,qa_dir);AddPart(target,"Fixture.lha",sizeof(target));f=fopen(target,"rb");CHECK(f!=NULL);CHECK(fread(data,1,7,f)==7&&!memcmp(data,"xx-lh5-",7));fclose(f);
 puts("PASS: interrupted transfer retry, commit, completion actions, readme and staging cleanup.");
 mode=2;fetches=opens=choices=retries=0;fail_first=0;CHECK(settings("cancel"));
 {int rc=download(0,NULL,"util/wb/Fixture.lha",0);printf("cancel diagnostics: rc=%d fetches=%d opens=%d choices=%d files=%d error=%s\n",rc,fetches,opens,choices,clean_count(),error_text);CHECK(rc==0&&fetches==1&&opens==0&&choices==0&&clean_count()==0);}
 puts("PASS: cancellation removes partial data and staging drawer.");
 mode=3;fetches=0;CHECK(settings("consent"));CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0&&fetches==0&&clean_count()==0);
 puts("PASS: cancelled initial consent never transfers or opens files.");
 mode=4;fetches=opens=choices=retries=0;CHECK(settings("invalid"));
 CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0&&opens==2&&choices==4&&clean_count()==2);
 puts("PASS: malformed archive cannot invoke the Install completion action.");
 mode=5;fetches=opens=choices=retries=0;CHECK(settings("commit-race"));
 CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0&&opens==0&&retries==1&&clean_count()==1);
 strcpy(target,qa_dir);AddPart(target,"Fixture.lha",sizeof(target));f=fopen(target,"rb");CHECK(f!=NULL);CHECK(fread(data,1,4,f)==4&&!memcmp(data,"KEEP",4));fclose(f);
 puts("PASS: file created during transfer is preserved when archive commit fails.");
 mode=6;fetches=opens=choices=retries=resume_seen=keep_seen=0;CHECK(settings("resume"));
 CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0 && resume_seen==1 && keep_seen==1 && clean_count()==2);
 puts("PASS: explicit Resume reuses checked staging and removes sidecar after commit.");
 mode=7;fetches=opens=choices=retries=resume_seen=keep_seen=0;CHECK(settings("keep-partial"));
 CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0 && keep_seen==1 && clean_count()==100);
 mode=6;CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0 && resume_seen==1 && clean_count()==2);
 puts("PASS: Keep partial survives one plugin invocation and resumes on the next explicit download.");
 mode=7;fetches=opens=choices=retries=resume_seen=keep_seen=restart_seen=0;CHECK(settings("restart-partial"));
 CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0 && clean_count()==100);
 mode=8;CHECK(download(0,NULL,"util/wb/Fixture.lha",0)==0 && !resume_seen && restart_seen==1 && clean_count()==2);
 puts("PASS: explicit Restart discards only owned partial state and starts cleanly.");
 {char drawer[240],part[240],slot[]="00",remote[401];struct BeamAminetPartial state;int old_fetches;
  struct MsgPort *reply,*manager_reply;struct IntuiMessage close_event;struct Beam68ReplyMessage *response;
  char *manager_args[5]={"qa","-","-",BEAM68_REPLY_PORT,"1234"};
  mode=9;CHECK(settings("partial-manager"));CHECK(reserve_drawer(qa_dir,drawer,sizeof(drawer)));
  strcpy(part,drawer);CHECK(AddPart(part,"archive.part",sizeof(part)));f=fopen(part,"wb");CHECK(f);fputs("xx-",f);fclose(f);
  state.offset=3;state.total=7;state.hash=beam_aminet_partial_hash(2166136261UL,(const unsigned char *)"xx-",3);strcpy(state.etag,"\"fixture\"");
  CHECK(beam_aminet_partial_save("/util/wb/Fixture.lha",part,&state));
  manager_reply=CreateMsgPort();CHECK(manager_reply);manager_reply->mp_Node.ln_Name=(STRPTR)BEAM68_REPLY_PORT;
  Forbid();if(FindPort((STRPTR)BEAM68_REPLY_PORT)){Permit();DeleteMsgPort(manager_reply);return 20;}AddPort(manager_reply);Permit();
  old_fetches=fetches;CHECK(partials_command(5,manager_args,"partials",NULL)==0);
  response=(struct Beam68ReplyMessage *)GetMsg(manager_reply);CHECK(response && !response->is_error && response->count==1 && strstr(response->rows[0].value,"aminet:partial 00"));FreeVec(response);
  CHECK(partials_command(5,manager_args,"partial",slot)==0 && fetches==old_fetches && beam_aminet_partial_info(part,remote,sizeof(remote),&state));
  response=(struct Beam68ReplyMessage *)GetMsg(manager_reply);CHECK(response && !response->is_error && response->count==6 && !strcmp(response->rows[3].value,"aminet:resume 00"));FreeVec(response);
  puts("PASS: retained partial list and details use bounded local metadata without networking.");
  IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",37);CHECK(IntuitionBase);
  progress_window=OpenWindowTags(NULL,WA_Title,(ULONG)"Aminet checking partial",WA_Width,440,WA_Height,150,
   WA_CloseGadget,TRUE,WA_IDCMP,IDCMP_CLOSEWINDOW,TAG_DONE);CHECK(progress_window);
  reply=CreateMsgPort();CHECK(reply);memset(&close_event,0,sizeof(close_event));close_event.ExecMessage.mn_ReplyPort=reply;
  close_event.ExecMessage.mn_Length=sizeof(close_event);close_event.Class=IDCMP_CLOSEWINDOW;close_event.IDCMPWindow=progress_window;
  PutMsg(progress_window->UserPort,(struct Message *)&close_event);cancelled=0;last_progress=~0UL;
  CHECK(beam_aminet_partial_load_progress("/util/wb/Fixture.lha",part,&state,verify_progress)==-1 && cancelled);
  CHECK(GetMsg(reply)!=NULL);DeleteMsgPort(reply);CloseWindow(progress_window);progress_window=NULL;
  CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;
  CHECK(beam_aminet_partial_load("/util/wb/Fixture.lha",part,&state));
  puts("PASS: closing verification cancels hashing and leaves retained bytes valid.");
  mode=10;CHECK(download_selected(0,NULL,"util/wb/Fixture.lha",0,0)==0 && fetches==old_fetches);
  CHECK(beam_aminet_partial_load("/util/wb/Fixture.lha",part,&state));mode=9;
  puts("PASS: the full download cancellation path preserves an unchanged retained partial during verification.");

  strcpy(target,qa_dir);CHECK(AddPart(target,"Fixture.lha",sizeof(target)));f=fopen(target,"wb");CHECK(f);fputs("KEEP",f);fclose(f);
  CHECK(partials_command(5,manager_args,"discard",slot)==0 && clean_count()==1 && fetches==old_fetches);
  response=(struct Beam68ReplyMessage *)GetMsg(manager_reply);CHECK(response && !response->is_error);FreeVec(response);
  RemPort(manager_reply);DeleteMsgPort(manager_reply);
  f=fopen(target,"rb");CHECK(f);CHECK(fread(data,1,4,f)==4 && !memcmp(data,"KEEP",4));fclose(f);
  CHECK(!beam_aminet_partial_info(part,remote,sizeof(remote),&state));
  puts("PASS: confirmed partial discard removes only owned staging data and preserves completed archives.");
 }

 {
  struct MsgPort *control=CreateMsgPort();struct BeamNoticeMessage *notice;
  char *args[5]={"qa","-","-","-","4321"};CHECK(control);
  control->mp_Node.ln_Name=(STRPTR)BEAM_PORT_NAME;
  Forbid();if(FindPort((STRPTR)BEAM_PORT_NAME)){Permit();DeleteMsgPort(control);return 20;}AddPort(control);Permit();
  notify_download(0,NULL,"util/wb/Fixture.lha","Target",0);CHECK(!GetMsg(control));
  notify_download(5,args,"util/wb/Fixture.lha","Target",0);
  notice=(struct BeamNoticeMessage *)GetMsg(control);
  CHECK(notice && notice->serial==4321 && !notice->failed && strstr(notice->body,"Fixture.lha"));FreeVec(notice);
  notify_download(5,args,"util/wb/Fixture.lha","Fixture failure",1);
  notice=(struct BeamNoticeMessage *)GetMsg(control);
  CHECK(notice && notice->failed && strstr(notice->body,"Fixture failure"));FreeVec(notice);
  Forbid();RemPort(control);Permit();DeleteMsgPort(control);
  puts("PASS: download result helper sends owned bounded success/failure messages to the resident without waiting.");
 }
 return 0;
}

int main(int argc,char **argv){return beam_run_with_stack(65536UL,qa_run,argc,argv);}

int beam_aminet_fetch_resume_checked(const char *remote,const char *destination,unsigned long limit,unsigned long seconds,
 int (*callback)(unsigned long,unsigned long),int (*verify)(unsigned long,unsigned long),char *error,unsigned int cap)
{
 struct BeamAminetPartial state;int checked;
 if(mode==10){
  struct IntuiMessage event;struct MsgPort *reply=CreateMsgPort();if(!reply)return 0;
  memset(&event,0,sizeof(event));event.ExecMessage.mn_ReplyPort=reply;event.ExecMessage.mn_Length=sizeof(event);
  event.Class=IDCMP_CLOSEWINDOW;event.IDCMPWindow=progress_window;PutMsg(progress_window->UserPort,(struct Message *)&event);
  checked=beam_aminet_partial_load_progress(remote,destination,&state,verify);
  if(!GetMsg(reply))return 0;
  DeleteMsgPort(reply);return checked==1;
 }
 checked=beam_aminet_partial_load_progress(remote,destination,&state,verify);
 if(checked<0)return 0;
 return beam_aminet_fetch_resume(remote,destination,limit,seconds,callback,error,cap);
}
