#include "install_update.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#define MAX_ENTRIES 256
#define PATH_CAP 240
struct Entry {char target[PATH_CAP],backup[PATH_CAP],stage[PATH_CAP];unsigned long old_hash,new_hash;int existed,watch;};
struct Journal {struct Entry entries[MAX_ENTRIES];int count,committed;};
#ifdef BEAM_UPDATE_TEST
int beam_update_fail_at;
#define FAULT(n) (beam_update_fail_at==(n))
#else
#define FAULT(n) 0
#endif
static int equal(const char *a,const char *b)
{while(*a && *b){int c=(unsigned char)*a++,d=(unsigned char)*b++;if(c>='A'&&c<='Z')c+=32;if(d>='A'&&d<='Z')d+=32;if(c!=d)return 0;}return !*a && !*b;}
static int valid(const char *s)
{
 const unsigned char *p=(const unsigned char *)s;
 if(!s || !*s || strlen(s)>220 || strstr(s,"//") || strstr(s,"/../") || strstr(s,"/./"))return 0;
 for(;*p;p++)if(*p<32 || *p==127 || strchr("|\"*`",*p))return 0;
 return 1;
}
static int filename(const char *root,char *out)
{if(!valid(root) || root[strlen(root)-1]=='/' || root[strlen(root)-1]==':')return 0;snprintf(out,PATH_CAP,"%s/.Beam68Update",root);return 1;}
static int hash_file(const char *path,unsigned long *hash)
{
 FILE *f=fopen(path,"rb");unsigned char b[4096];size_t n,i;unsigned long h=2166136261UL,total=0;int ok;
 if(!f)return 0;
 while((n=fread(b,1,sizeof(b),f))){total+=(unsigned long)n;if(total>134217728UL){fclose(f);return 0;}for(i=0;i<n;i++)h=((h^b[i])*16777619UL)&0xffffffffUL;}
 ok=!ferror(f);if(fclose(f))ok=0;if(ok)*hash=h;return ok;
}
static int exists(const char *path){struct stat st;return !stat(path,&st);}
static int allowed(const char *root,const char *target)
{
 static const char *external[]={"SYS:Prefs/Beam68Prefs","SYS:Prefs/Beam68Prefs.info","SYS:WBStartup/Beam68Start","SYS:WBStartup/Beam68Start.info",
 "ENVARC:Beam68/InstallDir","ENV:Beam68/InstallDir","ENVARC:Beam68/Beam68.cfg","ENV:Beam68/Beam68.cfg","ENVARC:Beam68/Aliases.txt","ENV:Beam68/Aliases.txt","ENVARC:Beam68/Snippets.txt",
 "LOCALE:Catalogs/deutsch/Beam68Prefs.catalog","LOCALE:Catalogs/svenska/Beam68Prefs.catalog",
 "LOCALE:Catalogs/deutsch/Beam68Plugins.catalog","LOCALE:Catalogs/svenska/Beam68Plugins.catalog",NULL};
 size_t n=strlen(root);int i;
 if(!valid(target) || strstr(target,".b68-") || strstr(target,".Beam68Update"))return 0;
 if(strlen(target)>n && target[n]=='/'){char prefix[PATH_CAP];memcpy(prefix,target,n);prefix[n]=0;if(equal(prefix,root))return 1;}
 for(i=0;external[i];i++)if(equal(target,external[i]))return 1;
 {static const char *bundled[]={"Calc","Clock","Memory","FileFinder","SystemCommands","DosTools","TaskManager","ClipboardTools","DateUtilities","WindowSwitcher","DeveloperTools","ARexxRunner","MusicControls","AminetBrowser","MusicLibrary","WHDLoad","DOpus","Wikipedia","AmiHASS",NULL};
  char setting[120];for(i=0;bundled[i];i++){snprintf(setting,sizeof(setting),"ENVARC:Beam68/Plugins/%s.cfg",bundled[i]);if(equal(target,setting))return 1;}}

 return 0;
}
static int copy_file(const char *from,const char *to,unsigned long expected)
{
 FILE *in=fopen(from,"rb"),*out;int fd;struct stat info;unsigned char b[4096];size_t n;unsigned long h;int ok=1;
 if(!in)return 0;
 if(stat(from,&info)){fclose(in);return 0;}
 fd=open(to,O_WRONLY|O_CREAT|O_EXCL,info.st_mode&0777);if(fd<0){fclose(in);return 0;}
 out=fdopen(fd,"wb");if(!out){close(fd);fclose(in);return 0;}
 while((n=fread(b,1,sizeof(b),in)))if(fwrite(b,1,n,out)!=n){ok=0;break;}
 if(ferror(in))ok=0;
 if(fclose(in))ok=0;
 if(fclose(out))ok=0;
 return ok && hash_file(to,&h) && h==expected;
}
static int free_sidecar(const char *target,char kind,char *out)
{int i;for(i=0;i<100;i++){snprintf(out,PATH_CAP,"%s.b68-%c%02d",target,kind,i);if(!exists(out))return 1;}return 0;}
static int sidecar_valid(const char *target,const char *name,char kind)
{
 size_t n=strlen(target);return strlen(name)==n+8 && !strncmp(name,target,n) && !strncmp(name+n,".b68-",5) && name[n+5]==kind && name[n+6]>='0' && name[n+6]<='9' && name[n+7]>='0' && name[n+7]<='9';
}
static int line(FILE *f,char *out,unsigned int cap)
{size_t n;if(!fgets(out,(int)cap,f))return 0;n=strlen(out);if(!n || out[n-1]!='\n')return 0;out[n-1]=0;return !strchr(out,'\r');}
static int number(const char *s,unsigned long *out)
{char *end;unsigned long n;if(!*s || *s=='-' || *s=='+')return 0;errno=0;n=strtoul(s,&end,16);if(errno || *end || n>0xffffffffUL)return 0;*out=n;return 1;}
static int read_journal(const char *root,struct Journal *j)
{
 char path[PATH_CAP],s[800],*parts[7],*p;FILE *f;int i,ok=1;struct Entry *e;
 memset(j,0,sizeof(*j));if(!filename(root,path))return 0;f=fopen(path,"rb");if(!f)return 0;
 if(!line(f,s,sizeof(s)) || strcmp(s,"Beam68-update-1") || !line(f,s,sizeof(s)) || !equal(s,root)){fclose(f);return 0;}
 while(fgets(s,sizeof(s),f)){
  size_t n=strlen(s);if(!n || s[n-1]!='\n'){if(feof(f))break;ok=0;break;}s[n-1]=0;
  if(!strcmp(s,"COMMIT")){j->committed=1;continue;}
  if(j->committed || j->count==MAX_ENTRIES){ok=0;break;}
  p=s;for(i=0;i<7;i++){parts[i]=p;if(i<6){p=strchr(p,'|');if(!p)break;*p++=0;}}
  if(i!=7){ok=0;break;}e=&j->entries[j->count];
  if((strcmp(parts[0],"0") && strcmp(parts[0],"1")) || (strcmp(parts[1],"0") && strcmp(parts[1],"1")) ||
    !number(parts[2],&e->old_hash) || !number(parts[3],&e->new_hash) || !allowed(root,parts[4]) ||
    strlen(parts[5])>=PATH_CAP || strlen(parts[6])>=PATH_CAP){ok=0;break;}
  e->existed=*parts[0]=='1';e->watch=*parts[1]=='1';strcpy(e->target,parts[4]);strcpy(e->backup,parts[5]);strcpy(e->stage,parts[6]);
  if((e->existed && !sidecar_valid(e->target,e->backup,'b')) || (!e->existed && *e->backup) ||
     !sidecar_valid(e->target,e->stage,'n')){ok=0;break;}
  for(i=0;i<j->count;i++)if(equal(e->target,j->entries[i].target)){ok=0;break;}
  if(!ok)break;
  j->count++;
 }
 if(ferror(f))ok=0;
 if(fclose(f))ok=0;
 return ok;
}
int beam_update_pending(const char *root){char path[PATH_CAP];return filename(root,path) && exists(path);}
int beam_update_begin(const char *root)
{
 char path[PATH_CAP];FILE *f;int ok,fd;
 if(!filename(root,path) || exists(path))return 0;
 fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return 0;
 f=fdopen(fd,"wb");if(!f){close(fd);return 0;}ok=fprintf(f,"Beam68-update-1\n%s\n",root)>0;if(fclose(f))ok=0;return ok;
}
static int prepare(const char *root,const char *source,const char *target,int watch)
{
 struct Journal *j=malloc(sizeof(*j));struct Entry e;char path[PATH_CAP];FILE *f;int i,ok=0;unsigned long h=0;
 if(!j)return 0;
 memset(&e,0,sizeof(e));
 if(!read_journal(root,j) || j->committed || !allowed(root,target) || j->count==MAX_ENTRIES)goto done;
 for(i=0;i<j->count;i++)if(equal(j->entries[i].target,target)){
  /* A watched external file can also be copied later by Installer. Its backup
     remains authoritative; the journal tracks it once. */
  if(j->entries[i].watch && !source){ok=1;goto done;}
  if(j->entries[i].watch && source){
   const struct Entry *watched=&j->entries[i];
   if(!hash_file(source,&h) || !copy_file(source,watched->stage,h))goto done;
   if(exists(target) && remove(target))goto done;
   ok=!rename(watched->stage,target);goto done;
  }
  goto done;
 }
 strcpy(e.target,target);e.watch=watch;e.existed=hash_file(target,&e.old_hash);
 if(exists(target) && !e.existed)goto done;
 if(e.existed && !free_sidecar(target,'b',e.backup))goto done;
 if(!free_sidecar(target,'n',e.stage))goto done;
 if(!watch && (!source || !hash_file(source,&e.new_hash)))goto done;
 if(!filename(root,path))goto done;
 f=fopen(path,"ab");if(!f)goto done;
 i=fprintf(f,"%d|%d|%08lx|%08lx|%s|%s|%s\n",e.existed,e.watch,e.old_hash,e.new_hash,e.target,e.backup,e.stage)>0;
 if(fclose(f))i=0;
 if(!i || FAULT(1))goto done;
 if(watch){if(e.existed && !copy_file(target,e.backup,e.old_hash))goto done;ok=1;goto done;}
 if(!copy_file(source,e.stage,e.new_hash) || FAULT(2))goto done;
 if(e.existed){if(!hash_file(target,&h) || h!=e.old_hash || rename(target,e.backup))goto done;}
 if(FAULT(3) || FAULT(4))goto done;
 if(rename(e.stage,target) || FAULT(5))goto done;
 ok=1;
done:free(j);return ok;
}
int beam_update_watch(const char *root,const char *target){return prepare(root,NULL,target,1);}
int beam_update_file(const char *root,const char *source,const char *target){return prepare(root,source,target,0);}
static int preserve(const char *path,char *conflict)
{int i;for(i=0;i<100;i++){snprintf(conflict,PATH_CAP,"%s.b68-c%02d",path,i);if(!exists(conflict) && !rename(path,conflict))return 1;}return 0;}
static int finish(const char *root,int commit)
{
 struct Journal *j=malloc(sizeof(*j));char path[PATH_CAP];FILE *f;int i,ok=0;unsigned long h;
 if(!j)return 0;
 if(!filename(root,path))goto done;
 if(!exists(path)){ok=!commit;goto done;}
 if(!read_journal(root,j))goto done;
 if(commit && !j->committed){
  for(i=0;i<j->count;i++)if(!j->entries[i].watch && (!hash_file(j->entries[i].target,&h) || h!=j->entries[i].new_hash))goto done;
  f=fopen(path,"ab");if(!f)goto done;i=fputs("COMMIT\n",f)>=0;if(fclose(f))i=0;if(!i)goto done;j->committed=1;
 }
 if(!j->committed)for(i=j->count-1;i>=0;i--){
  struct Entry *e=&j->entries[i];char conflict[PATH_CAP]="";int present=hash_file(e->target,&h);unsigned long current_hash=h;
  if(!present && exists(e->target)){
   struct stat info;
   if(!e->watch || !e->existed || stat(e->target,&info) || !S_ISDIR(info.st_mode) || rmdir(e->target))goto done;
  }
  if(e->existed){
   if(present && h==e->old_hash)continue;
   if(!hash_file(e->backup,&h) || h!=e->old_hash)goto done;
   if(present && !preserve(e->target,conflict))goto done;
   if(rename(e->backup,e->target))goto done;
   if(*conflict && !e->watch && current_hash==e->new_hash)remove(conflict);
  }else if(present){
   if(!e->watch && h==e->new_hash){if(remove(e->target))goto done;}
   else if(!preserve(e->target,conflict))goto done;
  }
 }
 for(i=0;i<j->count;i++){
  struct Entry *e=&j->entries[i];
  if(*e->backup && exists(e->backup) && remove(e->backup))goto done;
  if(*e->stage && exists(e->stage) && remove(e->stage))goto done;
 }
 if(remove(path))goto done;
 ok=1;
done:free(j);return ok;
}
int beam_update_recover(const char *root){return finish(root,0);}
int beam_update_commit(const char *root){return finish(root,1);}
