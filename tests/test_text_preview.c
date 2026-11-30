#include "text_preview.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){char text[4097];FILE *f;int i;
 assert(beam_text_preview_supported("SYS:ReadMe") && beam_text_preview_supported("RAM:Doc.GUIDE"));
 assert(!beam_text_preview_supported("SYS:Program") && !beam_text_preview_supported("RAM:file.lha"));
 f=fopen("build/preview-fixture.guide","wb");assert(f);fputs("@database test\n@node MAIN\nHello @{b}world@{ub}\n@system evil\n",f);fclose(f);
 assert(beam_text_preview_read("build/preview-fixture.guide",text,sizeof(text))==1 && strstr(text,"Hello world") && !strstr(text,"evil"));
 f=fopen("build/preview-fixture.txt","wb");assert(f);for(i=0;i<5000;i++)fputc('x',f);fclose(f);
 assert(beam_text_preview_read("build/preview-fixture.txt",text,sizeof(text))==2 && strlen(text)==4096);
 f=fopen("build/preview-fixture.txt","wb");assert(f);fputs("hello",f);fputc(0,f);fclose(f);
 assert(beam_text_preview_read("build/preview-fixture.txt",text,sizeof(text))==-1);
 assert(!beam_text_preview_read("build/missing.txt",text,sizeof(text)));
 remove("build/preview-fixture.guide");remove("build/preview-fixture.txt");puts("Bounded text preview, Guide data and binary rejection: PASS");return 0;}
